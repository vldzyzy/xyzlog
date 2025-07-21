#include "zlib_compress.h"

#include <iostream>

#include "internal_log.h"

namespace xyzlog {
namespace compress {

ZlibCompression::ZlibCompression() { ResetStream(); }

size_t ZlibCompression::Compress(const void* input, size_t input_size,
                                 void* output, size_t output_size) {
  if (!compress_stream_) {
    return 0;
  }

  compress_stream_->next_in =
      reinterpret_cast<Bytef*>(const_cast<void*>(input));
  compress_stream_->avail_in = static_cast<uInt>(input_size);
  compress_stream_->next_out = reinterpret_cast<Bytef*>(output);
  compress_stream_->avail_out = static_cast<uInt>(output_size);

  int ret;
  while (compress_stream_->avail_in > 0 &&
         ret != Z_BUF_ERROR) {  // 还有输入且缓冲区没满
    ret = deflate(compress_stream_.get(),
                  Z_SYNC_FLUSH);  // 成功Z_OK, 流状态错误Z_STREAM_ERROR,
                                  // 缓冲区不可用Z_BUFF_ERROR
    if (ret != Z_OK && ret != Z_BUF_ERROR) {  // 输出缓冲区满不当作错误
      LOG_ERROR("deflate error: {}", zError(ret));
      return 0;
    }
  }

  return output_size - compress_stream_->avail_out;
}

size_t ZlibCompression::CompressBound(size_t input_size) {
  return deflateBound(compress_stream_.get(), input_size);
}

std::string ZlibCompression::Decompress(const void* input, size_t input_size) {
  std::string output;
  output.resize(input_size * 4);

  decompress_stream_->next_in =
      reinterpret_cast<Bytef*>(const_cast<void*>(input));
  decompress_stream_->avail_in = static_cast<uInt>(input_size);

  size_t output_used = 0;
  int ret;
  while (decompress_stream_->avail_in > 0) {
    decompress_stream_->next_out =
        reinterpret_cast<Bytef*>(output.data() + output_used);
    decompress_stream_->avail_out =
        static_cast<uInt>(output.size() - output_used);

    ret = inflate(decompress_stream_.get(), Z_SYNC_FLUSH);

    if (ret != Z_OK && ret != Z_STREAM_END && ret != Z_BUF_ERROR) {
      LOG_ERROR("inflate error: {}", zError(ret));
      return {};
    }
    output_used = output.size() - decompress_stream_->avail_out;

    // 如果输出缓冲区大小不够，二倍扩容
    if (ret == Z_BUF_ERROR || decompress_stream_->avail_out == 0) {
      output.resize(output.size() * 2);
    }
  }

  output.resize(output_used);
  return output;
}

void ZlibCompression::ResetStream() {
  // 删除旧的，创建新的
  compress_stream_ =
      std::unique_ptr<z_stream, ZStreamDeflateDeleter>(new z_stream{});

  int32_t ret =
      deflateInit2(compress_stream_.get(), Z_DEFAULT_COMPRESSION, Z_DEFLATED,
                   MAX_WBITS, MAX_MEM_LEVEL, Z_DEFAULT_STRATEGY);
  if (ret != Z_OK) {
    LOG_ERROR("deflateInit2 failed: {}", zError(ret));
    compress_stream_.reset();
    return;
  }

  decompress_stream_ =
      std::unique_ptr<z_stream, ZStreamInflateDeleter>(new z_stream{});

  ret = inflateInit2(decompress_stream_.get(), MAX_WBITS);
  if (ret != Z_OK) {
    LOG_ERROR("inflateInit2 failed: {}", zError(ret));
    decompress_stream_.reset();
  }
}

}  // namespace compress
}  // namespace xyzlog