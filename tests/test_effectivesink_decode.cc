#include <gtest/gtest.h>
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/param_build.h>

#include <filesystem>
#include <fstream>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <vector>


// 假设您的头文件位于这些路径
#include "../decode/decode.h"
#include "crypto/ecdh_key.h"
#include "log_msg.h"
#include "sinks/effective_sink.h"


namespace fs = std::filesystem;
using namespace xyzlog;

// --- 测试代码开始 ---

// 测试固件，用于管理测试环境（如临时目录和密钥）
class EffectiveSinkTest : public ::testing::Test {
 protected:
  // 在整个测试套件开始前执行一次
  static void SetUpTestSuite() {
    // 创建一个唯一的临时目录用于存放所有测试用例的日志文件
    test_dir_ += std::to_string(time(nullptr));
    fs::create_directories(test_dir_);
  }

  // 在整个测试套件结束后执行一次
  static void TearDownTestSuite() {
    // 清理临时目录
    if (fs::exists(test_dir_)) {
      fs::remove_all(test_dir_);
    }
  }

  // 在每个测试用例开始前执行
  void SetUp() override {
    // 获取当前测试的名称
    const ::testing::TestInfo* const test_info =
        ::testing::UnitTest::GetInstance()->current_test_info();
    std::string test_name = test_info->name();

    // 为当前测试创建子文件夹
    test_subdir_ = test_dir_ / test_name;
    fs::create_directories(test_subdir_);

    // 使用固定的EC P-256曲线服务器密钥
    // 私钥 (32字节)
    server_private_key_ = {0xb9, 0x2f, 0x3c, 0xe6, 0x2f, 0xfb, 0x45, 0x68,
                           0x39, 0x96, 0xf0, 0x2a, 0xaf, 0x6c, 0xda, 0xf2,
                           0x89, 0x8a, 0x27, 0xbf, 0x39, 0x9b, 0x7e, 0x54,
                           0x21, 0xc2, 0xa1, 0xe5, 0x36, 0x12, 0x48, 0x5d};

    // 公钥 (65字节，P-256格式)
    server_public_key_ = {POINT_CONVERSION_UNCOMPRESSED,
                          0xcf,
                          0x20,
                          0xfb,
                          0x9a,
                          0x1d,
                          0x11,
                          0x6c,
                          0x5e,
                          0x9f,
                          0xec,
                          0x38,
                          0x87,
                          0x6c,
                          0x1d,
                          0x2f,
                          0x58,
                          0x47,
                          0xab,
                          0xa3,
                          0x9b,
                          0x79,
                          0x23,
                          0xe6,
                          0xeb,
                          0x94,
                          0x6f,
                          0x97,
                          0xdb,
                          0xa3,
                          0x7d,
                          0xbd,
                          0xe5,
                          0x26,
                          0xca,
                          0x07,
                          0x17,
                          0x8d,
                          0x26,
                          0x75,
                          0xff,
                          0xcb,
                          0x8e,
                          0xb6,
                          0x84,
                          0xd0,
                          0x24,
                          0x02,
                          0x25,
                          0x8f,
                          0xb9,
                          0x33,
                          0x6e,
                          0xcf,
                          0x12,
                          0x16,
                          0x2f,
                          0x5c,
                          0xcd,
                          0x86,
                          0x71,
                          0xa8,
                          0xbf,
                          0x1a,
                          0x47};

    server_key_ = std::make_unique<crypto::EcdhKey>(server_private_key_,
                                                    server_public_key_);
  }

  // 在每个测试用例结束后执行
  // void TearDown() override {
  //     // 清理临时目录
  //     if (fs::exists(test_dir_)) {
  //         fs::remove_all(test_dir_);
  //     }
  // }

  // 辅助函数：从文件中读取所有行
  std::vector<std::string> ReadLines(const fs::path& path) {
    std::vector<std::string> lines;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
      lines.push_back(line);
    }
    return lines;
  }

  inline static fs::path test_dir_ =
      "C:\\ceshi\\effective_sink_gtest";  // 所有测试用例共享的根目录
  fs::path test_subdir_;                  // 当前测试的子文件夹
  fs::path recovery_test_dir_;
  std::unique_ptr<crypto::EcdhKey> server_key_;
  std::vector<unsigned char> server_private_key_;
  std::vector<unsigned char> server_public_key_;
};

// 测试1：端到端的基本日志记录和解码
TEST_F(EffectiveSinkTest, EndToEndTest) {
  const std::string log_prefix = "end_to_end";
  std::vector<std::string> expected_messages;

  // 准备测试消息 - 单文件多条日志
  for (int i = 0; i < 10; ++i) {
    expected_messages.push_back(
        fmt::format("Message {}/10: Single file test", i + 1));
  }

  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(32, 126);  // ASCII可打印字符范围

  // 准备测试消息 - 多文件测试（使用长消息触发滚动）
  std::string large_message_prefix = "Large message part: ";
  std::string large_message_content;
  for (int j = 0; j < 1024; ++j) {
    large_message_content += static_cast<char>(dis(gen));
  }
  for (int i = 0; i < 5; ++i) {
    expected_messages.push_back(large_message_prefix + large_message_content +
                                fmt::format(" (part {}/5)", i + 1));
  }

  // 1. 设置并写入日志
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_);

    // 写入单文件多条日志
    for (const auto& msg_content : expected_messages) {
      LogMsg msg(LogLevel::kInfo, msg_content);
      sink.Log(msg);
    }

    sink.Flush();  // 确保数据写入文件
  }

  // 2. 找到所有生成的日志文件
  std::vector<fs::path> log_files;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.path().extension() == ".log" &&
        entry.path().filename().string().find(log_prefix) == 0) {
      log_files.push_back(entry.path());
    }
  }
  ASSERT_FALSE(log_files.empty()) << "No log files were created.";
  fmt::println("Found {} log files", log_files.size());

  // 3. 解码所有日志文件
  LogDecoder decoder(server_private_key_, server_public_key_);
  decoder.SetPattern("%v");  // 只输出原始消息内容

  std::vector<std::string> all_decoded_lines;
  for (const auto& log_file : log_files) {
    fs::path decoded_file =
        test_dir_ / (log_file.filename().string() + ".decoded.txt");
    decoder.DecodeFile(log_file, decoded_file);

    auto lines = ReadLines(decoded_file);
    all_decoded_lines.insert(all_decoded_lines.end(), lines.begin(),
                             lines.end());
    fmt::println("Decoded {} lines from {}", lines.size(),
                 log_file.filename().string());
  }

  // 4. 验证内容
  ASSERT_FALSE(all_decoded_lines.empty()) << "No log messages were decoded.";
  ASSERT_EQ(all_decoded_lines.size(), expected_messages.size())
      << "Expected to decode exactly " << expected_messages.size()
      << " messages.";

  // 验证所有消息都存在（顺序可能不同）
  for (const auto& expected_msg : expected_messages) {
    EXPECT_TRUE(std::find(all_decoded_lines.begin(), all_decoded_lines.end(),
                          expected_msg) != all_decoded_lines.end())
        << "Message was not decoded: " << expected_msg;
  }
}

// 测试2：文件滚动功能
TEST_F(EffectiveSinkTest, FileRollingTest) {
  const std::string log_prefix = "rolling_test";

  // 实际中我们会用更小的数据来快速触发滚动
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_,
                       std::chrono::minutes{5}, kilobytes(1));

    // 使用随机数据生成较长的有效UTF-8消息，确保能触发文件滚动且不被压缩
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(32, 126);  // ASCII可打印字符范围

    for (int i = 0; i < 5; ++i) {
      std::string long_msg;
      long_msg.reserve(1024 * 500);
      for (int j = 0; j < 1024 * 500; ++j) {
        long_msg += static_cast<char>(dis(gen));
      }
      sink.Log(LogMsg(LogLevel::kInfo, long_msg));
    }

    sink.Flush();
  }

  // 验证是否生成了多个日志文件
  int file_count = 0;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.path().extension() == ".log" &&
        entry.path().filename().string().find(log_prefix) == 0) {
      file_count++;
    }
  }
  EXPECT_GT(file_count, 1)
      << "File rolling did not occur, only one file was found.";
}

// 测试3：日志文件清理功能
TEST_F(EffectiveSinkTest, FileCleaningTest) {
  const std::string log_prefix = "cleaning_test";

  // 设置非常小的总大小限制来触发清理
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_,
                       std::chrono::seconds{5}, kilobytes(1), kilobytes(2000));
    // 使用随机数据生成较长的有效UTF-8消息，避免Protocol
    // Buffer的UTF-8警告且不被压缩
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(32, 126);  // ASCII可打印字符范围

    for (int i = 0; i < 8; ++i) {
      std::string long_msg;
      long_msg.reserve(1024 * 500);
      for (int j = 0; j < 1024 * 500; ++j) {
        long_msg += static_cast<char>(dis(gen));
      }
      sink.Log(LogMsg(LogLevel::kInfo, long_msg));
      sink.Flush();
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    std::this_thread::sleep_for(std::chrono::seconds(10));
  }
  // 手动触发清理（在实际代码中，这由后台线程完成）
  // 这里我们直接检查文件数量和总大小
  size_t total_size = 0;
  int file_count = 0;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.is_regular_file() && entry.path().extension() == ".log") {
      file_count++;
      total_size += fs::file_size(entry.path());
    }
  }

  EXPECT_LT(file_count, 8);
  EXPECT_LE(total_size, space_cast<bytes>(kilobytes(2000 + 512 * 2))
                            .count());  // 总大小应小于或等于2000KB + 两个cache
}

// 测试4：多线程写入
TEST_F(EffectiveSinkTest, MultiThreadTest) {
  const std::string log_prefix = "multithread";
  const int num_threads = 8;
  const int logs_per_thread = 100;
  std::vector<std::string> expected_messages;
  std::mutex msg_mutex;  // 用于保护expected_messages的互斥锁

  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_);
    std::vector<std::thread> threads;

    for (int i = 0; i < num_threads; ++i) {
      threads.emplace_back([&sink, i, logs_per_thread, &expected_messages,
                            &msg_mutex]() {
        for (int j = 0; j < logs_per_thread; ++j) {
          std::string msg_content =
              "Thread " + std::to_string(i) + " message " + std::to_string(j);
          {
            std::lock_guard<std::mutex> lock(msg_mutex);  // 加锁保护共享资源
            expected_messages.push_back(msg_content);
          }
          sink.Log(LogMsg(LogLevel::kDebug, msg_content));  // 已更新
        }
      });
    }

    for (auto& t : threads) {
      t.join();
    }
    sink.Flush();
  }

  // 解码并验证内容
  LogDecoder decoder(server_private_key_, server_public_key_);
  decoder.SetPattern("%v");  // 只输出原始消息内容

  std::vector<std::string> all_decoded_lines;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.path().extension() == ".log" &&
        entry.path().filename().string().find(log_prefix) == 0) {
      fs::path decoded_file =
          test_subdir_ / (entry.path().filename().string() + ".decoded.txt");
      decoder.DecodeFile(entry.path(), decoded_file);

      auto lines = ReadLines(decoded_file);
      all_decoded_lines.insert(all_decoded_lines.end(), lines.begin(),
                               lines.end());
    }
  }

  // 验证内容
  ASSERT_FALSE(all_decoded_lines.empty()) << "No log messages were decoded.";
  ASSERT_EQ(all_decoded_lines.size(), expected_messages.size())
      << "Expected to decode exactly " << expected_messages.size()
      << " messages.";

  // 验证所有消息都存在（顺序可能不同）
  for (const auto& expected_msg : expected_messages) {
    EXPECT_TRUE(std::find(all_decoded_lines.begin(), all_decoded_lines.end(),
                          expected_msg) != all_decoded_lines.end())
        << "Message was not decoded: " << expected_msg;
  }
}

// 测试5：崩溃恢复
TEST_F(EffectiveSinkTest, CrashRecovery) {
  const std::string log_prefix = "recovery";
  const std::string msg1 = "This message should be in the cache before crash.";
  const std::string msg2 = "This message is logged after recovery.";

  // 模拟程序崩溃
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_);
    sink.Log(LogMsg(LogLevel::kWarn, msg1));
  }
  // 模拟程序重启
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_);
    // 构造函数应自动处理上次遗留的缓存
    sink.Log(LogMsg(LogLevel::kInfo, msg2));
    sink.Flush();  // 确保所有内容（包括恢复的和新的）都写入文件
  }

  // 解码并验证所有日志文件
  LogDecoder decoder(server_private_key_, server_public_key_);
  decoder.SetPattern("%v");  // 设置解码格式为只输出原始消息

  std::vector<std::string> all_lines;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.is_regular_file() && entry.path().extension() == ".log") {
      fs::path decoded_file =
          entry.path().parent_path() /
          (entry.path().filename().string() + ".decoded.txt");
      decoder.DecodeFile(entry.path(), decoded_file);
      auto lines = ReadLines(decoded_file);
      all_lines.insert(all_lines.end(), lines.begin(), lines.end());
    }
  }

  // 3. 断言
  ASSERT_FALSE(all_lines.empty()) << "No log messages were decoded.";
  ASSERT_EQ(all_lines.size(), 2) << "Expected to recover exactly 2 messages.";

  // 验证两条消息都存在（顺序可能不同）
  EXPECT_TRUE(std::find(all_lines.begin(), all_lines.end(), msg1) !=
              all_lines.end())
      << "The message before the crash was not recovered.";
  EXPECT_TRUE(std::find(all_lines.begin(), all_lines.end(), msg2) !=
              all_lines.end())
      << "The message after the recovery was not logged.";
}

// // 测试6：解码器的健壮性
TEST_F(EffectiveSinkTest, DecoderRobustnessTest) {
  LogDecoder decoder(server_private_key_, server_public_key_);

  fs::path decoded_output = test_dir_ / "decoded_robust.txt";

  // 1. 尝试解码一个不存在的文件
  EXPECT_THROW(decoder.DecodeFile("non_existent_file.log", decoded_output),
               std::runtime_error);

  // 2. 尝试使用错误的密钥解码
  crypto::EcdhKey wrong_key;
  LogDecoder wrong_decoder(wrong_key.ExportPrivateKey(),
                           wrong_key.ExportPublicKey());

  // 先创建一个正常的日志文件
  fs::path valid_log_file;
  {
    EffectiveSink sink(test_subdir_, "valid_prefix", server_public_key_);
    sink.Log(LogMsg(LogLevel::kInfo, "some data"));  // 已更新
    sink.Flush();
    // 找到这个文件
    for (const auto& entry : fs::directory_iterator(test_subdir_)) {
      if (entry.path().filename().string().find("valid_prefix") == 0) {
        valid_log_file = entry.path();
        break;
      }
    }
  }
  ASSERT_FALSE(valid_log_file.empty());
  // 使用错误的解码器应该抛出异常
  EXPECT_THROW(wrong_decoder.DecodeFile(valid_log_file, decoded_output),
               std::runtime_error);
}

// Test 7: High-load stress test
TEST_F(EffectiveSinkTest, HighLoadStressTest) {
  const std::string log_prefix = "high_load_stress";
  const int num_threads = 16;
  const int logs_per_thread = 2000;
  const size_t total_logs = num_threads * logs_per_thread;
  std::vector<std::string> expected_messages(total_logs);

  // 1. Prepare messages
  for (int i = 0; i < num_threads; ++i) {
    for (int j = 0; j < logs_per_thread; ++j) {
      expected_messages[i * logs_per_thread + j] =
          fmt::format("Thread {} message {}/{}", i, j + 1, logs_per_thread);
    }
  }

  // 2. Write logs from multiple threads
  {
    EffectiveSink sink(test_subdir_, log_prefix, server_public_key_,
                       std::chrono::minutes(5), kilobytes(1));
    std::vector<std::thread> threads;

    for (int i = 0; i < num_threads; ++i) {
      threads.emplace_back([&sink, i, logs_per_thread, &expected_messages]() {
        for (int j = 0; j < logs_per_thread; ++j) {
          sink.Log(LogMsg(LogLevel::kInfo,
                          expected_messages[i * logs_per_thread + j]));
        }
      });
    }

    for (auto& t : threads) {
      t.join();
    }
    sink.Flush();
  }

  // 3. Verify that multiple log files were created
  std::vector<fs::path> log_files;
  for (const auto& entry : fs::directory_iterator(test_subdir_)) {
    if (entry.path().extension() == ".log" &&
        entry.path().filename().string().rfind(log_prefix, 0) == 0) {
      log_files.push_back(entry.path());
    }
  }
  EXPECT_GT(log_files.size(), 1)
      << "Expected multiple log files to be created under high load.";
  fmt::println("Found {} log files for high load test.", log_files.size());

  // 4. Decode all logs
  LogDecoder decoder(server_private_key_, server_public_key_);
  decoder.SetPattern("%v");

  std::vector<std::string> all_decoded_lines;
  for (const auto& log_file : log_files) {
    fs::path decoded_file =
        test_subdir_ / (log_file.filename().string() + ".decoded.txt");
    decoder.DecodeFile(log_file, decoded_file);

    auto lines = ReadLines(decoded_file);
    all_decoded_lines.insert(all_decoded_lines.end(), lines.begin(),
                             lines.end());
  }

  // 5. Verify the decoded content
  ASSERT_EQ(all_decoded_lines.size(), total_logs)
      << "Mismatch in the total number of decoded messages.";

  std::sort(all_decoded_lines.begin(), all_decoded_lines.end());
  std::sort(expected_messages.begin(), expected_messages.end());

  ASSERT_TRUE(std::equal(all_decoded_lines.begin(), all_decoded_lines.end(),
                         expected_messages.begin()))
      << "The decoded messages do not match the expected messages.";
}
