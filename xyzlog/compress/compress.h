#pragma once

#include <string>

namespace xyzlog {
namespace compress {

enum class Mode {
  None = 0,
  kCompress = 1 << 0,    // 1
  kDecompress = 1 << 1,  // 2
};

inline Mode operator|(Mode a, Mode b) {
  using T = std::underlying_type_t<Mode>;
  return static_cast<Mode>(static_cast<T>(a) | static_cast<T>(b));
}

inline Mode operator&(Mode a, Mode b) {
  using T = std::underlying_type_t<Mode>;
  return static_cast<Mode>(static_cast<T>(a) & static_cast<T>(b));
}

class Compressor {
 public:
  virtual ~Compressor() = default;

  virtual void Init(Mode modes) = 0;

  /**
   * @brief 压缩输入数据并将结果写入输出缓冲区
   *
   * 将输入的原始数据压缩，压缩后的结果存储到指定的输出缓冲区中。
   * 调用前需确保输出缓冲区的大小足够容纳压缩结果（可以通过 CompressBound
   * 接口预估所需大小）。
   *
   * @param  input        待压缩的原始数据指针
   * @param  input_size   待压缩数据的字节长度
   * @param  output       用于存储压缩结果的输出缓冲区指针
   * @param  output_size  输出缓冲区的总字节长度
   *
   * @return 实际压缩后的数据字节数
   */
  virtual size_t Compress(const void* input, size_t input_size, void* output,
                          size_t output_size) = 0;

  virtual size_t CompressBound(size_t input_size) = 0;

  virtual std::string Decompress(const void* data, size_t size) = 0;

  virtual void ResetCompress() = 0;

  virtual void ResetDecompress() = 0;
};
}  // namespace compress
}  // namespace xyzlog