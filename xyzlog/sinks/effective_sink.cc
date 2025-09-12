#include "effective_sink.h"

#include <fmt/chrono.h>
#include <fmt/core.h>

#include "compress/zstd_compress.h"
#include "compress/zlib_compress.h"
#include "context/context.h"
#include "crypto/aes_crypter.h"
#include "crypto/kdf.h"
#include "formatter/effective_formatter.h"
#include "internal_log.h"
#include "utils/file_util.h"
#include "utils/sys_util.h"


namespace xyzlog {

namespace fs = std::filesystem;

using namespace detail;

EffectiveSink::EffectiveSink(fs::path directory, std::string filename_prefix,
                             std::vector<unsigned char> server_pub_key,
                             std::chrono::seconds clean_interval,
                             kilobytes single_file_size,
                             kilobytes total_file_size)
    : log_directory_(std::move(directory)),
      log_filename_prefix_(std::move(filename_prefix)),
      server_pub_key_(std::move(server_pub_key)),
      clean_interval_(clean_interval),
      single_file_size_(single_file_size),
      total_file_size_(total_file_size) {
  task_runner_ = NEW_TASK_RUNNER(1);
  formatter_ = std::make_unique<EffectiveFormatter>();

  ecdh_key_ = std::make_unique<crypto::EcdhKey>();

  auto client_pub_key_ = ecdh_key_->ExportPublicKey();
  // LOG_DEBUG("服务端公钥： {}", crypto::BinToHex(server_pub_key_));
  // LOG_DEBUG("客户端公钥： {}", crypto::BinToHex(client_pub_key_));
  auto shared_secret = ecdh_key_->DeriveSharedSecret(server_pub_key_);
  if (shared_secret.empty()) {
    throw std::runtime_error(
        "EffectiveSink::EffectiveSink: derived shared secret failed");
  }
  auto derived_shared_secret = crypto::Hkdf(shared_secret, kHkdfSalt, kHkdfInfo,
                                            crypto::AesGcmCrypter::KEY_SIZE);
  if (derived_shared_secret.empty()) {
    throw std::runtime_error("EffectiveSink::EffectiveSink: Hkdf failed");
  }
  crypter_ = std::make_unique<crypto::AesGcmCrypter>(derived_shared_secret);
  // LOG_DEBUG("加密密钥： {}", crypto::BinToHex(derived_shared_secret));

  compressor_ = std::make_unique<compress::ZstdCompressor>();
  // compressor_ = std::make_unique<compress::ZlibCompressor>();
  compressor_->Init(compress::Mode::kCompress);

  primary_cache_ = std::make_unique<MmapAux>(log_directory_ / "primary_cache");
  secondary_cache_ =
      std::make_unique<MmapAux>(log_directory_ / "secondary_cache");

  // 确保之前的公钥与数据写入日志
  if (secondary_cache_->Size() > crypto::EcdhKey::kPublicKeySize) {
    is_secondary_cache_empty_.store(false);
    PostCacheToFile_();
    WAIT_TASK_IDLE(task_runner_);
    is_secondary_cache_empty_.store(true);
  }

  if (primary_cache_->Size() > crypto::EcdhKey::kPublicKeySize) {
    SwapCache_();
    is_secondary_cache_empty_.store(false);
    PostCacheToFile_();
    WAIT_TASK_IDLE(task_runner_);
    is_secondary_cache_empty_.store(true);
  }

  // 运行到这里，之前的缓存已经全部写入了，并携带正确公钥。开始设置新的公钥。
  primary_cache_->Clear();
  secondary_cache_->Clear();
  // 公钥存储在缓存头部
  primary_cache_->Push(client_pub_key_.data(), client_pub_key_.size());
  secondary_cache_->Push(client_pub_key_.data(), client_pub_key_.size());

  // 定时清理过期文件
  clean_task_id_ = POST_REPEATED_TASK(
      task_runner_, [this]() { CleanExpiredFiles_(); }, clean_interval_, -1);
}

EffectiveSink::~EffectiveSink() {
  // PostCacheToFile_();
  // WAIT_TASK_IDLE(task_runner_);
  CANCEL_REPEATED_TASK(clean_task_id_);
  if (ofs_.is_open()) {
    ofs_.close();
  }
}

void EffectiveSink::Log(const LogMsg& msg) {
  thread_local MemoryBuf buf;
  formatter_->Format(msg, &buf);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (primary_cache_->Size() == crypto::EcdhKey::kPublicKeySize) {
      compressor_->ResetCompress();
    }
    compressed_buf_.resize(compressor_->CompressBound(buf.size()));
    auto compressed_size =
        compressor_->Compress(buf.data(), buf.size(), compressed_buf_.data(),
                              compressed_buf_.size());
    if (compressed_size == 0) {
      LOG_ERROR("EffectiveSink::Log: compress failed");
      return;
    }
    encryped_buf_.resize(
        crypto::AesGcmCrypter::GetEncryptedSize(compressed_size));
    auto encryped_size = crypter_->Encrypt(
        compressed_buf_.data(), compressed_size, encryped_buf_.data());
    // LOG_DEBUG("加密后的密文： {}", crypto::BinToHex(std::vector<unsigned
    // char>(encryped_buf_.data(), encryped_buf_.data() + encryped_size)));

    if (encryped_size == 0) {
      LOG_ERROR("EffectiveSink::Log: encrypt failed");
      return;
    }
    WriteToCache_(encryped_buf_.data(), encryped_size);
    // 缓存落盘：交换缓存，从缓存落盘
    // NeedCacheToFile_()非线程安全
    if (NeedCacheToFile_()) {
      // 从缓存空：正常，交换后落盘
      // 从缓存不空：上次落盘还没完成, 跳过
      if (is_secondary_cache_empty_.exchange(false)) {
        SwapCache_();
        PostCacheToFile_();
      }
    }
  }
}

void EffectiveSink::Flush() {
  PostCacheToFile_();
  WAIT_TASK_IDLE(task_runner_);
  if (is_secondary_cache_empty_.exchange(false)) {
    std::lock_guard<std::mutex> lock(mutex_);
    SwapCache_();
  }
  PostCacheToFile_();
  WAIT_TASK_IDLE(task_runner_);
}

void EffectiveSink::FlushWithSync() {
  Flush();
  // 强制将数据同步到磁盘
  if (ofs_.is_open()) {
    ofs_.flush();
  }
}

void EffectiveSink::SwapCache_() {
  std::swap(primary_cache_, secondary_cache_);
}

void EffectiveSink::WriteToCache_(const unsigned char* data, size_t size) {
  ItemHeader item_header;
  item_header.size = size;
  primary_cache_->Push(&item_header, sizeof(ItemHeader));
  primary_cache_->Push(data, size);
}

bool EffectiveSink::NeedCacheToFile_() const {
  return primary_cache_->GetRatio() > 0.8;
}

void EffectiveSink::CacheToFile_() {
  if (is_secondary_cache_empty_.load()) {
    return;
  }
  OpenFile_();
  if (!ofs_.is_open()) {
    // 文件未能成功打开，直接返回
    LOG_ERROR("EffectiveSink::CacheToFile_: File is not open");
    secondary_cache_->Clear();
    is_secondary_cache_empty_.store(true);
    return;
  }
  ChunkHeader chunk_header;
  chunk_header.size =
      secondary_cache_->Size() - crypto::EcdhKey::kPublicKeySize;
  memcpy(chunk_header.pub_key, secondary_cache_->Data(),
         crypto::EcdhKey::kPublicKeySize);
  ofs_.write(reinterpret_cast<char*>(&chunk_header), sizeof(chunk_header));
  ofs_.write(reinterpret_cast<char*>(secondary_cache_->Data() +
                                     crypto::EcdhKey::kPublicKeySize),
             chunk_header.size);

  secondary_cache_->Resize(crypto::EcdhKey::kPublicKeySize);
  is_secondary_cache_empty_.store(true);
}

void EffectiveSink::PostCacheToFile_() {
  POST_TASK(task_runner_, [this]() { CacheToFile_(); });
}

void EffectiveSink::OpenFile_() {
  if (!fs::exists(log_directory_)) {
    fs::create_directories(log_directory_);
  }
  bool needs_new_file = false;
  // 首次调用或者文件不存在
  if (log_file_path_.empty() || !ofs_.is_open()) {
    needs_new_file = true;
  } else {
    // 检查文件是否存在
    if (fs::exists(log_file_path_)) {
      // 文件大小是否超过限制
      ofs_.seekp(0, std::ios::end);
      auto current_pos = ofs_.tellp();
      if (current_pos >= space_cast<bytes>(single_file_size_).count()) {
        needs_new_file = true;
      }
    } else {  // 文件被意外删除
      needs_new_file = true;
    }
  }

  if (needs_new_file) {
    // 如果当前有打开的文件，先关闭
    if (ofs_.is_open()) {
      ofs_.close();
    }
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::string filename = fmt::format(
        "{}_{:%Y%m%d%H%M%S}", log_filename_prefix_, fmt::localtime(time_t_now));
    fs::path base_path = log_directory_ / filename;

    // 同一秒内写入多个文件，导致重名，就添加 index 后缀
    fs::path candidate_path = base_path;
    candidate_path += ".log";
    int index = 1;
    while (fs::exists(candidate_path)) {
      candidate_path = base_path;
      candidate_path += "_" + std::to_string(index++);
      candidate_path += ".log";
    }
    log_file_path_ = candidate_path;
    // 打开新文件
    ofs_.open(log_file_path_, std::ios::binary | std::ios::app);
    if (!ofs_.is_open()) {
      LOG_ERROR("EffectiveSink::OpenFile_: Failed to open file {}",
                log_file_path_.string());
    }
  }
}

void EffectiveSink::CleanExpiredFiles_() {
  std::vector<fs::path> files;
  for (auto& entry : fs::directory_iterator(log_directory_)) {
    if (entry.path().extension() == ".log") {
      files.push_back(entry.path());
    }
  }
  std::sort(files.begin(), files.end(),
            [](const fs::path& lhs, const fs::path& rhs) {
              return fs::last_write_time(lhs) > fs::last_write_time(rhs);
            });
  size_t total_bytes = space_cast<bytes>(total_file_size_).count();
  size_t used_bytes = 0;
  for (auto& file : files) {
    used_bytes += fs::file_size(file);
    if (used_bytes > total_bytes) {
      fs::remove(file);
    }
  }
}

}  // namespace xyzlog