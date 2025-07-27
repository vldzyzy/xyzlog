#pragma once

#include <zstd.h>

#include <memory>

#include "compress.h"

namespace xyzlog {
namespace compress {

struct ZstdCCtxDeleter {
  void operator()(ZSTD_CCtx* ctx) { ZSTD_freeCCtx(ctx); }
};

struct ZstdDCtxDeleter {
  void operator()(ZSTD_DCtx* ctx) { ZSTD_freeDCtx(ctx); }
};

class ZstdCompression final : public Compression {
 public:
  ZstdCompression();
  ~ZstdCompression() override = default;

  ZstdCompression(ZstdCompression&& other) = default;
  ZstdCompression& operator=(ZstdCompression&& other) = default;

  // 返回压缩后的大小
  size_t Compress(const void* input, size_t input_size, void* output,
                  size_t output_size) override;

  // 返回估算的压缩大小，是一个上限
  size_t CompressBound(size_t input_size) override;

  std::string Decompress(const void* data, size_t size) override;

  void ResetStream() override;

  void ResetCompressStream();

  void ResetDecompressStream();

 private:
  std::unique_ptr<ZSTD_CCtx, ZstdCCtxDeleter> compress_ctx_;
  std::unique_ptr<ZSTD_DCtx, ZstdDCtxDeleter> decompress_ctx_;
};

}  // namespace compress
}  // namespace xyzlog