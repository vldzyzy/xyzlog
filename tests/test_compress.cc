#include <gtest/gtest.h>

#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "compress/zstd_compress.h"

// 1. 移动构造函数
TEST(CompressorSuite, MoveConstructorWorks) {
  const std::string original_data = "测试移动构造函数";
  xyzlog::compress::ZstdCompressor compressor_original;
  compressor_original.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);

  // 使用 std::move 将 compressor_original 的资源转移给 compressor_new
  xyzlog::compress::ZstdCompressor compressor_new(
      std::move(compressor_original));

  // 现在 compressor_new 应该是可用的，而 compressor_original 变为空壳
  size_t bound = compressor_new.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor_new.Compress(original_data.data(), original_data.size(),
                              compressed_buffer.data(), bound);
  ASSERT_GT(compressed_size, 0);
  std::string decompressed_data = 
      compressor_new.Decompress(compressed_buffer.data(), compressed_size);
  EXPECT_EQ(original_data, decompressed_data);
}

// 2. 移动赋值运算符
TEST(CompressorSuite, MoveAssignmentWorks) {
  const std::string original_data = "测试移动赋值运算符";
  xyzlog::compress::ZstdCompressor compressor_original;
  compressor_original.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);
  xyzlog::compress::ZstdCompressor compressor_new;  // 创建一个新的目标对象

  // 使用 std::move 将 compressor_original 的资源赋值给 compressor_new
  compressor_new = std::move(compressor_original);

  // 现在 compressor_new 应该是可用的
  size_t bound = compressor_new.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor_new.Compress(original_data.data(), original_data.size(),
                              compressed_buffer.data(), bound);
  ASSERT_GT(compressed_size, 0);
  std::string decompressed_data = 
      compressor_new.Decompress(compressed_buffer.data(), compressed_size);
  EXPECT_EQ(original_data, decompressed_data);
}

// 3. 基本压缩解压缩
TEST(CompressorSuite, BasicCompressorAndDecompression) {
  // 准备数据
  const std::string original_data = 
      "你好，世界！这是一段用来测试的文本。Hello World!";
  xyzlog::compress::ZstdCompressor compressor;
  compressor.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);


  // 压缩
  size_t bound = compressor.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor.Compress(original_data.data(), original_data.size(),
                          compressed_buffer.data(), bound);

  ASSERT_GT(compressed_size, 0);

  // 解压
  std::string decompressed_data = 
      compressor.Decompress(compressed_buffer.data(), compressed_size);

  // 验证
  EXPECT_EQ(original_data, decompressed_data);
}

// 4：处理空字符串
TEST(CompressorSuite, HandlesEmptyString) {
  const std::string original_data = "";
  xyzlog::compress::ZstdCompressor compressor;
  compressor.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);

  // 压缩
  size_t bound = compressor.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor.Compress(original_data.data(), original_data.size(),
                          compressed_buffer.data(), bound);

  // 解压
  std::string decompressed_data = 
      compressor.Decompress(compressed_buffer.data(), compressed_size);

  // 验证
  EXPECT_EQ(original_data, decompressed_data);
}

// 5：处理高压缩率的数据（大量重复字符）
TEST(CompressorSuite, HandlesHighlyCompressibleData) {
  // 准备10KB的重复数据
  const std::string original_data(10 * 1024, 'A');
  xyzlog::compress::ZstdCompressor compressor;
  compressor.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);

  // 压缩
  size_t bound = compressor.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor.Compress(original_data.data(), original_data.size(),
                          compressed_buffer.data(), bound);

  // 压缩率应该很高，压缩后体积远小于原始体积
  ASSERT_GT(compressed_size, 0);
  ASSERT_LT(compressed_size, original_data.size() / 10);

  // 解压
  std::string decompressed_data = 
      compressor.Decompress(compressed_buffer.data(), compressed_size);

  // 验证
  EXPECT_EQ(original_data, decompressed_data);
}

// 6：处理几乎不可压缩的随机数据
TEST(CompressorSuite, HandlesIncompressibleData) {
  // 准备1KB的随机数据
  std::string original_data;
  original_data.resize(1024);
  std::mt19937 gen(123);  // 使用固定的种子以保证测试结果可重复
  std::uniform_int_distribution<> distrib(0, 255);
  for (char& c : original_data) {
    c = static_cast<char>(distrib(gen));
  }

  xyzlog::compress::ZstdCompressor compressor;
  compressor.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);

  // 压缩
  size_t bound = compressor.CompressBound(original_data.size());
  std::vector<char> compressed_buffer(bound);
  size_t compressed_size = 
      compressor.Compress(original_data.data(), original_data.size(),
                          compressed_buffer.data(), bound);

  ASSERT_GT(compressed_size, 0);

  // 解压
  std::string decompressed_data = 
      compressor.Decompress(compressed_buffer.data(), compressed_size);

  // 验证
  EXPECT_EQ(original_data, decompressed_data);
}

// 7：调用ResetStream后，对象可以被复用
TEST(CompressorSuite, CanBeReusedAfterReset) {
  xyzlog::compress::ZstdCompressor compressor;
  compressor.Init(xyzlog::compress::Mode::kCompress | xyzlog::compress::Mode::kDecompress);

  // --- 第一次压缩/解压 ---
  const std::string data1 = "第一次使用的数据";
  size_t bound1 = compressor.CompressBound(data1.size());
  std::vector<char> compressed1(bound1);
  size_t compressed_size1 = compressor.Compress(data1.data(), data1.size(),
                                                compressed1.data(), bound1);
  std::string decompressed1 = 
      compressor.Decompress(compressed1.data(), compressed_size1);
  ASSERT_EQ(data1, decompressed1);

  // --- 重置流 ---
  compressor.ResetCompress();
  compressor.ResetDecompress();

  // --- 第二次压缩/解压，使用完全不同的数据 ---
  const std::string data2 = "这是第二次使用的数据，在重置之后。";
  size_t bound2 = compressor.CompressBound(data2.size());
  std::vector<char> compressed2(bound2);
  size_t compressed_size2 = compressor.Compress(data2.data(), data2.size(),
                                                compressed2.data(), bound2);
  std::string decompressed2 = 
      compressor.Decompress(compressed2.data(), compressed_size2);
  ASSERT_EQ(data2, decompressed2);
}