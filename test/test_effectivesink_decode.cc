#include <gtest/gtest.h>
#include <filesystem>
#include <thread>
#include <vector>
#include <string>
#include <fstream>
#include <numeric>
#include <string_view>

// 假设您的头文件位于这些路径
#include "sinks/effective_sink.h"
#include "../decode/decode.h"
#include "log_msg.h"
#include "crypto/ecdh_key.h"

namespace fs = std::filesystem;
using namespace xyzlog;

// --- 测试代码开始 ---

// 测试固件，用于管理测试环境（如临时目录和密钥）
class EffectiveSinkTest : public ::testing::Test {
protected:
    // 在每个测试用例开始前执行
    void SetUp() override {
        // 创建一个唯一的临时目录用于存放日志文件
        test_dir_ = fs::temp_directory_path() / "effective_sink_gtest" / std::to_string(time(nullptr));
        fs::create_directories(test_dir_);

        // 为测试生成一对密钥（服务器私钥和公钥）
        // LogDecoder 使用私钥，EffectiveSink 使用公钥
        server_key_ = std::make_unique<crypto::EcdhKey>();
        server_private_key_ = server_key_->ExportPrivateKey();
        server_public_key_ = server_key_->ExportPublicKey();
    }

    // 在每个测试用例结束后执行
    void TearDown() override {
        // 清理临时目录
        if (fs::exists(test_dir_)) {
            fs::remove_all(test_dir_);
        }
    }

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

    fs::path test_dir_;
    std::unique_ptr<crypto::EcdhKey> server_key_;
    std::vector<unsigned char> server_private_key_;
    std::vector<unsigned char> server_public_key_;
};

// 测试1：端到端的基本日志记录和解码
TEST_F(EffectiveSinkTest, EndToEndTest) {
    const std::string log_prefix = "end_to_end";
    const std::string expected_msg_content = "Hello, world! This is a test message.";
    
    // 1. 设置并写入日志
    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_);
        LogMsg msg(LogLevel::kInfo, expected_msg_content); // 已更新构造函数调用
        sink.Log(msg);
        sink.Flush(); // 确保数据写入文件
    }

    // 2. 找到生成的日志文件
    fs::path log_file;
    for (const auto& entry : fs::directory_iterator(test_dir_)) {
        if (entry.path().extension() == ".log" && entry.path().filename().string().find(log_prefix) == 0) {
            log_file = entry.path();
            break;
        }
    }
    ASSERT_FALSE(log_file.empty()) << "Log file was not created.";

    // 3. 解码日志文件
    LogDecoder decoder(server_private_key_);
    fs::path decoded_file = test_dir_ / "decoded.txt";
    decoder.SetPattern("%v"); // 只输出原始消息内容
    decoder.DecodeFile(log_file, decoded_file);

    // 4. 验证内容
    auto lines = ReadLines(decoded_file);
    ASSERT_EQ(lines.size(), 1);
    EXPECT_EQ(lines[0], expected_msg_content);
}

// 测试2：文件滚动功能
TEST_F(EffectiveSinkTest, FileRollingTest) {
    const std::string log_prefix = "rolling_test";
    
    // 实际中我们会用更小的数据来快速触发滚动
    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_,
                           std::chrono::minutes{5}, megabytes(0.001), megabytes(100)); // 1KB
        
        std::string long_msg(500, 'A'); // 创建一个较长的消息
        for (int i = 0; i < 5; ++i) { // 写入多次以确保超过1KB
            sink.Log(LogMsg(LogLevel::kInfo, long_msg + std::to_string(i))); // 已更新
        }
        sink.Flush();
    }

    // 验证是否生成了多个日志文件
    int file_count = 0;
    for (const auto& entry : fs::directory_iterator(test_dir_)) {
        if (entry.path().extension() == ".log" && entry.path().filename().string().find(log_prefix) == 0) {
            file_count++;
        }
    }
    EXPECT_GT(file_count, 1) << "File rolling did not occur, only one file was found.";
}

// 测试3：日志文件清理功能
TEST_F(EffectiveSinkTest, FileCleaningTest) {
    const std::string log_prefix = "cleaning_test";
    
    // 设置非常小的总大小限制来触发清理
    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_,
                           std::chrono::minutes{5}, megabytes(0.001), megabytes(0.002)); // Single: 1KB, Total: 2KB
        
        std::string long_msg(800, 'B'); // ~0.8KB
        // 创建4个文件，总大小约为3.2KB，应会触发清理
        for (int i = 0; i < 4; ++i) {
            sink.Log(LogMsg(LogLevel::kInfo, long_msg)); // 已更新
            sink.Flush(); // 每次都flush来创建独立的文件
            std::this_thread::sleep_for(std::chrono::seconds(1)); // 确保文件名因时间戳而不同
        }
    }

    // 手动触发清理（在实际代码中，这由后台线程完成）
    // 这里我们直接检查文件数量和总大小
    size_t total_size = 0;
    int file_count = 0;
    for (const auto& entry : fs::directory_iterator(test_dir_)) {
        if (entry.is_regular_file() && entry.path().extension() == ".log") {
            file_count++;
            total_size += fs::file_size(entry.path());
        }
    }

    EXPECT_LT(file_count, 4);
    EXPECT_LE(total_size, (size_t)(2 * 1024 + 100)); // 总大小应小于或等于2KB（加一点容错）
}

// 测试4：多线程写入
TEST_F(EffectiveSinkTest, MultiThreadTest) {
    const std::string log_prefix = "multithread";
    const int num_threads = 8;
    const int logs_per_thread = 100;

    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_);
        std::vector<std::thread> threads;

        for (int i = 0; i < num_threads; ++i) {
            threads.emplace_back([&sink, i, logs_per_thread]() {
                for (int j = 0; j < logs_per_thread; ++j) {
                    std::string msg_content = "Thread " + std::to_string(i) + " message " + std::to_string(j);
                    sink.Log(LogMsg(LogLevel::KDebug, msg_content)); // 已更新
                }
            });
        }

        for (auto& t : threads) {
            t.join();
        }
        sink.Flush();
    }

    // 解码并验证总行数
    LogDecoder decoder(server_private_key_);
    fs::path decoded_file = test_dir_ / "decoded_mt.txt";
    fs::path log_file;
    for (const auto& entry : fs::directory_iterator(test_dir_)) {
        if (entry.path().extension() == ".log") {
            log_file = entry.path();
            break;
        }
    }
    ASSERT_FALSE(log_file.empty());
    decoder.DecodeFile(log_file, decoded_file);

    auto lines = ReadLines(decoded_file);
    EXPECT_EQ(lines.size(), num_threads * logs_per_thread);
}

// 测试5：崩溃恢复（模拟程序退出后重启）
TEST_F(EffectiveSinkTest, CrashRecoveryTest) {
    const std::string log_prefix = "recovery";
    const std::string msg1 = "This message should be in the cache before crash.";
    const std::string msg2 = "This message is logged after recovery.";

    // 1. 模拟第一次运行，日志写入缓存但未落盘
    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_);
        sink.Log(LogMsg(LogLevel::kWarn, msg1)); // 已更新
        // 不调用 Flush()，直接析构，模拟程序崩溃
    }

    // 2. 模拟程序重启，创建新的 Sink 实例
    {
        EffectiveSink sink(test_dir_, log_prefix, server_public_key_);
        // 构造函数应自动处理上次遗留的缓存
        sink.Log(LogMsg(LogLevel::kInfo, msg2)); // 已更新
        sink.Flush();
    }
    
    // 3. 解码并验证
    LogDecoder decoder(server_private_key_);
    decoder.SetPattern("%v");
    fs::path decoded_file = test_dir_ / "decoded_recovery.txt";
    fs::path log_file;
    for (const auto& entry : fs::directory_iterator(test_dir_)) {
        if (entry.path().extension() == ".log") {
            log_file = entry.path();
            break;
        }
    }
    ASSERT_FALSE(log_file.empty());
    decoder.DecodeFile(log_file, decoded_file);

    auto lines = ReadLines(decoded_file);
    ASSERT_EQ(lines.size(), 2);
    // 顺序可能取决于实现，但两条消息都应该存在
    EXPECT_TRUE(std::find(lines.begin(), lines.end(), msg1) != lines.end());
    EXPECT_TRUE(std::find(lines.begin(), lines.end(), msg2) != lines.end());
}


// 测试6：解码器的健壮性
TEST_F(EffectiveSinkTest, DecoderRobustnessTest) {
    LogDecoder decoder(server_private_key_);
    fs::path decoded_output = test_dir_ / "decoded_robust.txt";

    // 1. 尝试解码一个不存在的文件
    EXPECT_THROW(decoder.DecodeFile("non_existent_file.log", decoded_output), std::runtime_error);

    // 2. 尝试解码一个空文件
    fs::path empty_file = test_dir_ / "empty.log";
    std::ofstream(empty_file).close();

    // 3. 尝试使用错误的密钥解码
    crypto::EcdhKey wrong_key;
    LogDecoder wrong_decoder(wrong_key.ExportPrivateKey());
    
    // 先创建一个正常的日志文件
    fs::path valid_log_file;
    {
        EffectiveSink sink(test_dir_, "valid_prefix", server_public_key_);
        sink.Log(LogMsg(LogLevel::kInfo, "some data")); // 已更新
        sink.Flush();
        // 找到这个文件
         for (const auto& entry : fs::directory_iterator(test_dir_)) {
            if (entry.path().filename().string().find("valid_prefix") == 0) {
                valid_log_file = entry.path();
                break;
            }
        }
    }
    ASSERT_FALSE(valid_log_file.empty());
    // 使用错误的解码器应该抛出异常
    EXPECT_THROW(wrong_decoder.DecodeFile(valid_log_file, decoded_output), std::runtime_error);
}
