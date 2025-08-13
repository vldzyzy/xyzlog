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

class ZstdCompressor final : public Compressor {
 public:
  ZstdCompressor() = default;
  ~ZstdCompressor() override = default;

  ZstdCompressor(ZstdCompressor&& other) = default;
  ZstdCompressor& operator=(ZstdCompressor&& other) = default;

  void Init(Mode modes) override;

  // 返回压缩后的大小
  size_t Compress(const void* input, size_t input_size, void* output,
                  size_t output_size) override;

  // 压缩结束，添加帧尾标记，返回本次写入output的数据的长度
  size_t FinishCompress(void* output);

  // 返回估算的压缩大小，是一个上限
  size_t CompressBound(size_t input_size) override;

  std::string Decompress(const void* data, size_t size) override;

  void ResetCompress() override;

  void ResetDecompress() override;

 private:
  bool enable_compress_{false};
  bool enable_decompress_{false};
  std::unique_ptr<ZSTD_CCtx, ZstdCCtxDeleter> compress_ctx_;
  std::unique_ptr<ZSTD_DCtx, ZstdDCtxDeleter> decompress_ctx_;
};

}  // namespace compress
}  // namespace xyzlog