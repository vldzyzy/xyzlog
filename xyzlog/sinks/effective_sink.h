#pragma once

#include "compress/compress.h"
#include "context/context.h"
#include "crypto/ecdh_key.h"
#include "crypto/crypter.h"
#include "mmap/mmap_aux.h"
#include "sinks/sink.h"
#include "space.h"

#include <filesystem>
#include <chrono>
#include <mutex>
#include <atomic>

namespace xyzlog {

namespace detail {
struct ChunkHeader {
    static constexpr uint64_t kMagic = 0xdeadbeefabcd1234;
    uint64_t magic{kMagic};
    uint64_t size{0};
    char pub_key[128]{};
};

struct ItemHeader {
    static constexpr uint32_t kMagic = 0xcafebabe;
    uint32_t magic{kMagic};
    uint32_t size{0};
};

const std::vector<unsigned char> kHkdfInfo = {
    'x', 'y', 'z', 'l', 'o', 'g', '-', 'v', '1', '-', 
    'a', 'e', 's', '1', '2', '8', 'g', 'c', 'm'
};

const std::vector<unsigned char> kHkdfSalt = {
    0xDA, 0x9A, 0x3E, 0x6E, 0xCE, 0x3B, 0x4A, 0x2A,
    0x8A, 0x2E, 0x9A, 0x3A, 0x4A, 0x3A, 0x2E, 0x8A
};
}

class EffectiveSink final : public LogSink {
public:
    explicit EffectiveSink(std::filesystem::path directory, std::string filename_prefix, std::vector<unsigned char> peer_pub_key, std::chrono::minutes interval_ = std::chrono::minutes{5}, megabytes single_file_size = megabytes(4), megabytes total_file_size = megabytes(1000));

    ~EffectiveSink() override = default;

    EffectiveSink(const EffectiveSink&) = delete;
    EffectiveSink& operator=(const EffectiveSink&) = delete;

    void Log(const LogMsg& msg) override;

    void SetFormatter(std::unique_ptr<Formatter> formatter) override {};

    void Flush() override;

private:

    void SwapCache_();

    void WriteToCache_(const unsigned char* data, size_t size);

    bool NeedCacheToFile_() const;

    void CacheToFile_();

    void PostCacheToFile_();

    void CleanExpiredFiles_();

    void CheckFilePath_();

private:
    std::filesystem::path log_directory_;
    std::string log_filename_prefix_;
    std::vector<unsigned char> server_pub_key_;
    std::chrono::minutes clean_interval_;
    megabytes single_file_size_;
    megabytes total_file_size_;

    std::mutex mutex_;
    ctx::TaskRunnerTag task_runner_;

    std::unique_ptr<Formatter> formatter_;
    std::unique_ptr<crypto::EcdhKey> ecdh_key_;
    std::unique_ptr<crypto::Crypter> crypter_;
    std::unique_ptr<compress::Compressor> compressor_;

    std::unique_ptr<MmapAux> primary_cache_;
    std::unique_ptr<MmapAux> secondary_cache_;
    std::atomic<bool> is_secondary_cache_empty_{true};

    std::filesystem::path log_file_path_;
    std::vector<unsigned char> client_pub_key_;

    std::vector<unsigned char> compressed_buf_;
    std::vector<unsigned char> encryped_buf_;

};

}