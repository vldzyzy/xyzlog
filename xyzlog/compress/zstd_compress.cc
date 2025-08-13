#include "zstd_compress.h"

#include "internal_log.h"

namespace xyzlog {
namespace compress {

void ZstdCompressor::Init(Mode modes) {
  if ((modes & Mode::kCompress) != Mode::None) {
    enable_compress_ = true;
    compress_ctx_ =
    std::unique_ptr<ZSTD_CCtx, ZstdCCtxDeleter>(ZSTD_createCCtx());
    size_t ret =
        ZSTD_CCtx_setParameter(compress_ctx_.get(), ZSTD_c_compressionLevel, 5);
    if (ZSTD_isError(ret)) {
      LOG_ERROR("ZSTD_CCtx_setParameter failed: {}", ZSTD_getErrorName(ret));
      compress_ctx_.reset();
    }
  }
  if ((modes & Mode::kDecompress) != Mode::None) {
    enable_decompress_ = true;
    decompress_ctx_ =
        std::unique_ptr<ZSTD_DCtx, ZstdDCtxDeleter>(ZSTD_createDCtx());
  }
}

size_t ZstdCompressor::Compress(const void* input, size_t input_size,
                                 void* output, size_t output_size) {
  ZSTD_inBuffer in = {input, input_size, 0};
  ZSTD_outBuffer out = {output, output_size, 0};

  size_t ret;
  while (in.pos < in.size) {
    ret = ZSTD_compressStream2(compress_ctx_.get(), &out, &in, ZSTD_e_flush);
    if (ZSTD_isError(ret)) {
      LOG_ERROR("ZSTD_compressStream2 failed: {}", ZSTD_getErrorName(ret));
      return 0;
    }
  }

  return out.pos;
}

size_t ZstdCompressor::FinishCompress(void* output) {
  ZSTD_inBuffer in = {nullptr, 0, 0};
  size_t ret;
  constexpr size_t kFinalChunkSize = 7;
  do {
    char output_chunk[kFinalChunkSize];
    ZSTD_outBuffer out = {output_chunk, sizeof(output_chunk), 0};
    size_t ret = ZSTD_compressStream2(compress_ctx_.get(), &out, &in, ZSTD_e_end);
    if (ZSTD_isError(ret)) {
      LOG_ERROR("ZSTD_compressStream2 failed: {}", ZSTD_getErrorName(ret));
      return ret;
    }
    if (out.pos > 0) {
      memcpy(output, out.dst, out.pos);
      output = static_cast<char*>(output) + out.pos;
    }
  } while (ret != 0);
  return 0; // 成功
}


std::string ZstdCompressor::Decompress(const void* input, size_t input_size) {
  if (input_size == 0) {
    return {};
  }

  // 初始输出缓冲大小：ZSTD_DStreamOutSize() 通常为 128KB（zstd 推荐输出块大小）
  std::string output(ZSTD_DStreamOutSize() * 20, '\0');

  ZSTD_inBuffer in = {input, input_size, 0};

  size_t ret;
  size_t output_used = 0;  // 累加已解压输出长度

  do {
    // 检查并扩容输出缓冲（如果已用满）
    if (output_used == output.size()) {
      size_t old_size = output.size();
      output.resize(old_size * 2, '\0');
    }

    ZSTD_outBuffer out = {
        reinterpret_cast<unsigned char*>(output.data()) + output_used,
        output.size() - output_used, 0};

    ret = ZSTD_decompressStream(
        decompress_ctx_.get(), &out,
        &in);  // ret=0，当前帧完成。ret>0，需要至少ret字节的输出空间。ret<0：错误

    if (ZSTD_isError(ret)) {
      LOG_ERROR("ZSTD_decompressStream failed: {}", ZSTD_getErrorName(ret));
      return {};
    }
    output_used += out.pos;
    // 无帧尾部格式的输入，从这里跳出
    if (ret > 0 && in.pos == in.size && out.pos == 0) {
      break;
    }

  } while (in.pos < in.size || ret != 0);  // 输入全部解压 + 帧结束

  output.resize(output_used);

  return output;
}

size_t ZstdCompressor::CompressBound(size_t input_size) {
  return ZSTD_compressBound(input_size);
}

void ZstdCompressor::ResetCompress() {
  if (enable_compress_) {
    ZSTD_CCtx_reset(compress_ctx_.get(), ZSTD_reset_session_only);
  }
}

void ZstdCompressor::ResetDecompress() {
  if (enable_decompress_) {
    ZSTD_DCtx_reset(decompress_ctx_.get(), ZSTD_reset_session_only);
  }
}

}  // namespace compress
}  // namespace xyzlog
