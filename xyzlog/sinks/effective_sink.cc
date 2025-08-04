#include "effective_sink.h"

#include "context/context.h"
#include "formatter/effective_formatter.h"
#include "crypto/aes_crypter.h"
#include "crypto/kdf.h"
#include "utils/file_util.h"
#include "utils/sys_util.h"
#include "internal_log.h"
#include "compress/zstd_compress.h"

#include <fmt/core.h>
#include <fmt/chrono.h>

#include <fstream>

namespace xyzlog {

namespace fs = std::filesystem;

using namespace detail;

EffectiveSink::EffectiveSink(fs::path directory, std::string filename_prefix, std::vector<unsigned char> peer_pub_key, std::chrono::minutes interval, megabytes single_file_size, megabytes total_file_size)
: log_directory_(directory), log_filename_prefix_(filename_prefix), server_pub_key_(peer_pub_key), clean_interval_(interval), single_file_size_(single_file_size), total_file_size_(total_file_size) {
    task_runner_ = NEW_TASK_RUNNER(1);
    formatter_ = std::make_unique<EffectiveFormatter>();

    ecdh_key_ = std::make_unique<crypto::EcdhKey>();

    client_pub_key_ = ecdh_key_->ExportPublicKey();
    auto shared_secret = ecdh_key_->DeriveSharedSecret(server_pub_key_);
    if (shared_secret.empty()) {
        throw std::runtime_error("EffectiveSink::EffectiveSink: derived shared secret failed");
    }
    auto derived_shared_secret = crypto::Hkdf(shared_secret, kHkdfSalt, kHkdfInfo, crypto::AesGcmCrypter::KEY_SIZE);
    if (derived_shared_secret.empty()) {
        throw std::runtime_error("EffectiveSink::EffectiveSink: Hkdf failed");
    }
    crypter_ = std::make_unique<crypto::AesGcmCrypter>(derived_shared_secret);

    compressor_ = std::make_unique<compress::ZstdCompressor>();
    compressor_->Init(compress::Mode::kCompress);

    primary_cache_ = std::make_unique<MmapAux>(log_directory_ / "primary_cache");
    secondary_cache_ = std::make_unique<MmapAux>(log_directory_ / "secondary_cache");

    // 缓存落盘
    if (!secondary_cache_->Empty()) {
        PostCacheToFile_();
        WAIT_TASK_IDLE(task_runner_);
        is_secondary_cache_empty_.store(true);
    }

    if (!primary_cache_->Empty()) {
        SwapCache_();
        PostCacheToFile_();
    }
    // 定时清理过期文件
    POST_REPEATED_TASK(task_runner_, [this]() { CleanExpiredFiles_(); }, clean_interval_, -1);
}

void EffectiveSink::Log(const LogMsg& msg) {
    thread_local MemoryBuf buf;
    formatter_->Format(msg, &buf);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (primary_cache_->Empty()) {
            compressor_->ResetCompress();
        }
        compressed_buf_.reserve(compressor_->CompressBound(buf.size()));
        auto compressed_size = compressor_->Compress(buf.data(), buf.size(), compressed_buf_.data(), compressed_buf_.capacity());
        if (compressed_size == 0) {
            LOG_ERROR("EffectiveSink::Log: compress failed");
            return;
        }
        encryped_buf_.reserve(crypto::AesGcmCrypter::GetEncryptedSize(compressed_size));
        auto encryped_size = crypter_->Encrypt(compressed_buf_.data(), compressed_size, encryped_buf_.data());
        if (encryped_size == 0) {
            LOG_ERROR("EffectiveSink::Log: encrypt failed");
            return;
        }
        WriteToCache_(encryped_buf_.data(), encryped_buf_.size());
        // 缓存落盘：交换缓存，从缓存落盘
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
        SwapCache_();
    }
    PostCacheToFile_();
    WAIT_TASK_IDLE(task_runner_);
}

void EffectiveSink::SwapCache_() {
    std::lock_guard<std::mutex> lock(mutex_);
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
    CheckFilePath_();
    ChunkHeader chunk_header;
    chunk_header.size = secondary_cache_->Size();
    memcpy(chunk_header.pub_key, client_pub_key_.data(), client_pub_key_.size());
    std::ofstream ofs(log_file_path_, std::ios::binary | std::ios::app);
    ofs.write(reinterpret_cast<char*>(&chunk_header), sizeof(chunk_header));
    ofs.write(reinterpret_cast<char*>(secondary_cache_->Data()), chunk_header.size);
    ofs.close();

    secondary_cache_->Clear();
    is_secondary_cache_empty_.store(true);
}

void EffectiveSink::PostCacheToFile_() {
    POST_TASK(task_runner_, [this]() { CacheToFile_(); });
}

void EffectiveSink::CheckFilePath_() {
    if (!fs::exists(log_directory_)) {
        fs::create_directories(log_directory_);
    }
    bool needs_new_file = false;
    // 首次调用或者文件不存在
    if (log_file_path_.empty() || !fs::exists(log_file_path_)) {
        needs_new_file = true;
    } else {    // 文件大小超过限制
        auto file_size = fs::file_size(log_file_path_);
        if (file_size > space_cast<bytes>(single_file_size_).count()) {
            needs_new_file = true;
        }
    }

    if (needs_new_file) {
        auto now = std::chrono::system_clock::now();
        std::string filename = fmt::format("{}_{:%Y%m%d%H%M%S}", log_filename_prefix_, now);
        fs::path base_path = log_directory_ / filename;
        
        // 重名就添加 index 后缀
        fs::path candidate_path = base_path;
        candidate_path += ".log";
        int index = 1;
        while (fs::exists(candidate_path)) {
            candidate_path = base_path;
            candidate_path += "_" + std::to_string(index++);
            candidate_path += ".log";
        }
        log_file_path_ = candidate_path;
    }
}

void EffectiveSink::CleanExpiredFiles_() {
    std::vector<fs::path> files;
    for (auto& entry : fs::directory_iterator(log_directory_)) {
        if (entry.path().extension() == ".log") {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end(), [](const fs::path& lhs, const fs::path& rhs) { return fs::last_write_time(lhs) > fs::last_write_time(rhs); });
    size_t total_bytes = space_cast<bytes>(total_file_size_).count();
    size_t used_bytes = 0;
    for (auto& file : files) {
        used_bytes += fs::file_size(file);
        if (used_bytes > total_bytes) {
            fs::remove(file);
        }
    }

}

}