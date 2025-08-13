#pragma once

#include <zlib.h>

#include <memory>

#include "compress.h"


namespace xyzlog {
namespace compress {

struct ZStreamDeflateDeleter {
  void operator()(z_stream* stream) {
    if (stream) {
      deflateEnd(stream);
      delete stream;
    }
  }
};

struct ZStreamInflateDeleter {
  void operator()(z_stream* stream) {
    if (stream) {
      inflateEnd(stream);
      delete stream;
    }
  }
};

class ZlibCompressor final : public Compressor {
 public:
  ZlibCompressor() = default;
  ~ZlibCompressor() override = default;

  ZlibCompressor(ZlibCompressor&& other) = default;
  ZlibCompressor& operator=(ZlibCompressor&& other) = default;

  void Init(Mode modes) override;

  // 返回压缩后的大小
  size_t Compress(const void* input, size_t input_size, void* output,
                  size_t output_size) override;

  // 返回估算的压缩大小，是一个上限
  size_t CompressBound(size_t input_size) override;

  std::string Decompress(const void* data, size_t size) override;

  void ResetCompress() override;

  void ResetDecompress() override;

 private:
  bool enable_compress_{false};
  bool enable_decompress_{false};
  std::unique_ptr<z_stream, ZStreamDeflateDeleter> compress_stream_;
  std::unique_ptr<z_stream, ZStreamInflateDeleter> decompress_stream_;
};

}  // namespace compress
}  // namespace xyzlog