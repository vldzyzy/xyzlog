#include <fstream>
#include <vector>
#include <string>
#include "defer.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <chrono>
#include <thread>
#include <filesystem>
#include <fmt/format.h>
#include "sinks/effective_sink.h"
#include "log_handle.h"
#include <memory>
#include "logger.h"
#include "decode.h"

using namespace xyzlog;
namespace fs = std::filesystem;

// 生成指定长度的随机字符串
bool g_random_initialized = false;
std::mt19937 g_random_engine;

void InitRandom() {
    if (!g_random_initialized) {
        auto seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        g_random_engine.seed(static_cast<unsigned int>(seed));
        g_random_initialized = true;
    }
}

std::string GenerateRandomString(size_t length) {
    InitRandom();
    const std::string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::string result;
    result.reserve(length);
    std::uniform_int_distribution<> dist(0, static_cast<int>(chars.size() - 1));
    for (size_t i = 0; i < length; ++i) {
        result.push_back(chars[dist(g_random_engine)]);
    }
    return result;
}

// 生成随机长度的随机字符串，长度在min_length和max_length之间
std::string GenerateRandomStringWithRandomLength(size_t min_length, size_t max_length) {
    InitRandom();
    std::uniform_int_distribution<> dist_length(min_length, max_length);
    size_t length = dist_length(g_random_engine);
    return GenerateRandomString(length);
}

// 函数声明
void benchmarkBasicLogSpeed();
void benchmarkDifferentMessageSizes();
void benchmarkMultiThreadedLogging();
void benchmarkCompressionRatio();
void benchmarkFileRotation(const std::vector<unsigned char>& server_pub_key);

std::pair<std::vector<unsigned char>, std::vector<unsigned char>> GetKeyPair() {
    std::ifstream ifs("C:\\ceshi\\server_key.bin", std::ios::binary);
    DEFER {
        ifs.close();
    };
    std::vector<unsigned char> server_pub_key(65);
    std::vector<unsigned char> server_priv_key(32);

    ifs.read(reinterpret_cast<char*>(server_pub_key.data()), server_pub_key.size());
    ifs.read(reinterpret_cast<char*>(server_priv_key.data()), server_priv_key.size());
    return {server_pub_key, server_priv_key};
}

int main() {
    auto [server_pub_key, server_priv_key] = GetKeyPair();
    fs::create_directories("C:\\ceshi\\log");

    auto sink_ptr = std::make_shared<EffectiveSink>("C:\\ceshi\\log", "test", server_pub_key, std::chrono::minutes(5), megabytes(100), megabytes(1000));

    auto log_handle_ptr = std::make_shared<LogHandle>(sink_ptr);
    log_handle_ptr->SetLevel(LogLevel::kInfo);
    EXT_LOGGER_INIT(log_handle_ptr);

    // 1. 单线程基本性能测试
    benchmarkBasicLogSpeed();

    // 2. 不同消息大小性能测试
    benchmarkDifferentMessageSizes();

    // 3. 多线程并发写入性能测试
    benchmarkMultiThreadedLogging();

    // 4. 压缩率测试
    // benchmarkCompressionRatio();

    EXT_LOG_FLUSH();

    return 0;
}

// 模拟真实日志消息的函数
std::string GenerateRealisticLogMessage(int index) {
    InitRandom();
    std::uniform_int_distribution<> dist(0, 9);
    int type = dist(g_random_engine);
    
    switch (type) {
        case 0:
            return fmt::format("User {} logged in from IP 192.168.1.{}", index % 1000, index % 255);
        case 1:
            return fmt::format("Database query executed in {}ms: SELECT * FROM users WHERE id = {}", index % 500, index);
        case 2:
            return fmt::format("HTTP request processed: GET /api/users/{} - Status: 200 - Duration: {}ms", index, index % 100);
        case 3:
            return fmt::format("Cache miss for key 'user_profile_{}', fetching from database", index);
        case 4:
            return fmt::format("File uploaded: document_{}.pdf, size: {} KB", index, index % 10000);
        case 5:
            return fmt::format("Email sent to user{}: 'Welcome to our service' - MessageID: msg_{}", index, index);
        case 6:
            return fmt::format("Payment processed: Order #{}, Amount: ${:.2f}, Status: SUCCESS", index, (index % 1000) / 10.0);
        case 7:
            return fmt::format("Background job completed: data_sync_task_{} - Duration: {}s", index, index % 60);
        case 8:
            return fmt::format("Session expired for user {}, redirecting to login page", index % 500);
        default:
            return fmt::format("System health check: CPU: {}%, Memory: {}%, Disk: {}%", index % 100, (index + 20) % 100, (index + 40) % 100);
    }
}

// 1. 单线程基本性能测试
void benchmarkBasicLogSpeed() {
    fmt::print("\n=== 单线程基本性能测试 ===\n");
    const int log_count = 500000;  // 增加到50万条
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < log_count; ++i) {
        std::string realistic_msg = GenerateRealisticLogMessage(i);
        EXT_LOG_INFO("{}", realistic_msg);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    double logs_per_second = log_count / (duration / 1000.0);

    fmt::print("写入 {} 条日志耗时: {} ms\n", log_count, duration);
    fmt::print("每秒可写入日志: {:.2f} 条\n", logs_per_second);
    fmt::print("平均每条日志耗时: {:.3f} μs\n", (duration * 1000.0) / log_count);
}



// 生成不同大小的真实日志消息
std::string GenerateRealisticLogMessageWithSize(int index, int target_size) {
    std::string base_msg = GenerateRealisticLogMessage(index);
    
    if (base_msg.length() >= target_size) {
        return base_msg.substr(0, target_size);
    }
    
    // 如果消息太短，添加详细信息来达到目标大小
    std::string padding;
    int remaining = target_size - base_msg.length();
    
    if (remaining > 0) {
        padding = fmt::format(" [Details: Request ID: {}, Session: sess_{}, User-Agent: Mozilla/5.0, Timestamp: {}, Additional data: {}]", 
                             index, index % 10000, 
                             std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(),
                             GenerateRandomString(std::max(1, remaining - 150)));
    }
    
    std::string result = base_msg + padding;
    if (result.length() > target_size) {
        result = result.substr(0, target_size);
    }
    
    return result;
}

// 2. 不同消息大小性能测试
void benchmarkDifferentMessageSizes() {
    fmt::print("\n=== 不同消息大小性能测试 ===\n");
    const int log_count = 100000;  // 增加到10万条

    // 测试小消息(50字节左右)
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < log_count; ++i) {
        std::string msg = GenerateRealisticLogMessageWithSize(i, 50);
        EXT_LOG_INFO("{}", msg);
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    fmt::print("小消息(50字节): {} 条, 耗时: {} ms, 速度: {:.2f} 条/秒\n", log_count, duration, log_count / (duration / 1000.0));

    // 测试中消息(200字节左右)
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < log_count; ++i) {
        std::string msg = GenerateRealisticLogMessageWithSize(i, 200);
        EXT_LOG_INFO("{}", msg);
    }
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    fmt::print("中消息(200字节): {} 条, 耗时: {} ms, 速度: {:.2f} 条/秒\n", log_count, duration, log_count / (duration / 1000.0));

    // 测试中大消息(500字节左右)
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < log_count; ++i) {
        std::string msg = GenerateRealisticLogMessageWithSize(i, 500);
        EXT_LOG_INFO("{}", msg);
    }
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    fmt::print("中大消息(500字节): {} 条, 耗时: {} ms, 速度: {:.2f} 条/秒\n", log_count, duration, log_count / (duration / 1000.0));

    // 测试大消息(1KB左右)
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < log_count; ++i) {
        std::string msg = GenerateRealisticLogMessageWithSize(i, 1024);
        EXT_LOG_INFO("{}", msg);
    }
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    fmt::print("大消息(1KB): {} 条, 耗时: {} ms, 速度: {:.2f} 条/秒\n", log_count, duration, log_count / (duration / 1000.0));

    // 测试超大消息(5KB左右)
    const int large_log_count = 20000;  // 超大消息减少数量
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < large_log_count; ++i) {
        std::string msg = GenerateRealisticLogMessageWithSize(i, 5120);
        EXT_LOG_INFO("{}", msg);
    }
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    fmt::print("超大消息(5KB): {} 条, 耗时: {} ms, 速度: {:.2f} 条/秒\n", large_log_count, duration, large_log_count / (duration / 1000.0));
}

// 3. 多线程并发写入性能测试
void benchmarkMultiThreadedLogging() {
    fmt::print("\n=== 多线程并发写入性能测试 ===\n");
    
    // 测试不同线程数的性能
    std::vector<int> thread_counts = {2, 4, 8, 16};
    const int logs_per_thread = 100000;  // 每个线程10万条日志
    
    for (int thread_count : thread_counts) {
        std::vector<std::thread> threads;
        auto start = std::chrono::high_resolution_clock::now();

        for (int t = 0; t < thread_count; ++t) {
            threads.emplace_back([t, logs_per_thread]() {
                for (int i = 0; i < logs_per_thread; ++i) {
                    // 使用真实的日志消息
                    std::string realistic_msg = GenerateRealisticLogMessage(t * logs_per_thread + i);
                    EXT_LOG_INFO("[Thread-{}] {}", t, realistic_msg);
                }
            });
        }

        // 等待所有线程完成
        for (auto& thread : threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        int total_logs = thread_count * logs_per_thread;
        double logs_per_second = total_logs / (duration / 1000.0);
        double avg_latency_us = (duration * 1000.0) / total_logs;

        fmt::print("{} 线程并发写入 {} 条日志耗时: {} ms\n", thread_count, total_logs, duration);
        fmt::print("每秒可写入日志: {:.2f} 条\n", logs_per_second);
        fmt::print("平均每条日志耗时: {:.3f} μs\n", avg_latency_us);
        fmt::print("---\n");
        
        // 在测试之间稍作停顿，让系统稳定
         std::this_thread::sleep_for(std::chrono::seconds(2));
     }
}

// 获取文件大小的辅助函数
size_t GetFileSize(const std::string& file_path) {
    std::ifstream file(file_path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return 0;
    }
    return static_cast<size_t>(file.tellg());
}

// 清理测试目录
void CleanupTestDirectory(const std::string& test_dir) {
    try {
        if (fs::exists(test_dir)) {
            fs::remove_all(test_dir);
        }
    } catch (const std::exception& e) {
        fmt::print("清理目录失败: {}\n", e.what());
    }
}

// 4. 压缩率测试
void benchmarkCompressionRatio() {
    fmt::print("\n=== 日志压缩率测试 ===\n");
    
    // 创建测试目录
    std::string test_base_dir = "C:\\ceshi\\compression_test";
    CleanupTestDirectory(test_base_dir);
    fs::create_directories(test_base_dir);
    
    auto [server_pub_key, server_priv_key] = GetKeyPair();
    
    // 测试不同类型的日志数据
    std::vector<std::pair<std::string, std::string>> test_scenarios = {
        {"repetitive", "重复性日志"},
        {"realistic", "真实日志"},
        {"json", "JSON格式日志"},
        {"mixed", "混合类型日志"}
    };
    
    const int logs_per_test = 50000;  // 每个测试写入5万条日志
    
    for (const auto& [type, description] : test_scenarios) {
        fmt::print("\n--- {} 压缩测试 ---\n", description);
        
        std::string test_dir = test_base_dir + "\\" + type;
        fs::create_directories(test_dir);
        
        // 创建专用的日志sink
        auto sink_ptr = std::make_shared<EffectiveSink>(
            test_dir, type, server_pub_key, 
            std::chrono::minutes(60),  // 60分钟轮转
            megabytes(100),           // 100MB文件大小
            megabytes(1000)           // 1GB总大小限制
        );
        
        auto log_handle_ptr = std::make_shared<LogHandle>(sink_ptr);
        log_handle_ptr->SetLevel(LogLevel::kInfo);
        
        // 记录开始时间
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // 根据类型生成不同的日志
        for (int i = 0; i < logs_per_test; ++i) {
            if (type == "repetitive") {
                // 重复性日志
                log_handle_ptr->Log(LogLevel::kInfo, "Repetitive log message for compression testing. Index: {}", i);
            } else if (type == "realistic") {
                // 真实日志
                std::string realistic_msg = GenerateRealisticLogMessage(i);
                log_handle_ptr->Log(LogLevel::kInfo, "{}", realistic_msg);
            } else if (type == "json") {
                // JSON格式日志
                log_handle_ptr->Log(LogLevel::kInfo, 
                    R"({{"timestamp":"{}","level":"INFO","message":"User operation completed","user_id":{},"session_id":"sess_{}","ip":"192.168.1.{}","duration_ms":{}}})",
                    std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(),
                    i % 10000, i % 100000, i % 255, i % 1000);
            } else if (type == "mixed") {
                // 混合类型日志
                switch (i % 4) {
                    case 0:
                        log_handle_ptr->Log(LogLevel::kInfo, "Repetitive message {}", i);
                        break;
                    case 1:
                        log_handle_ptr->Log(LogLevel::kInfo, "{}", GenerateRealisticLogMessage(i));
                        break;
                    case 2:
                        log_handle_ptr->Log(LogLevel::kWarn, "Warning: Operation {} took longer than expected", i);
                        break;
                    case 3:
                        log_handle_ptr->Log(LogLevel::kError, "Error processing request {}: {}", i, GenerateRandomString(20));
                        break;
                }
            }
        }
        
        // 强制刷新日志并同步到磁盘
        log_handle_ptr->FlushWithSync();
        
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
        
        // 等待一下确保文件写入完成
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // 统计压缩后的日志文件大小（排除缓存文件）
        size_t compressed_size = 0;
        size_t original_size = 0;
        int file_count = 0;
        std::string log_file_path;
        
        try {
            for (const auto& entry : fs::recursive_directory_iterator(test_dir)) {
                if (entry.is_regular_file()) {
                    std::string filename = entry.path().filename().string();
                    // 排除缓存文件，只处理.log文件
                    if (filename != "primary_cache" && filename != "secondary_cache" && filename.find(".log") != std::string::npos) {
                        size_t file_size = GetFileSize(entry.path().string());
                        compressed_size += file_size;
                        file_count++;
                        log_file_path = entry.path().string();
                        fmt::print("  压缩日志文件: {} - 大小: {} bytes\n", filename, file_size);
                        
                        // 使用decode模块解码日志文件获取原始大小
                        try {
                            LogDecoder decoder(server_priv_key, server_pub_key);
                            std::string decoded_file = test_dir + "\\decoded_" + filename + ".txt";
                            decoder.DecodeFile(entry.path(), decoded_file);
                            
                            size_t decoded_size = GetFileSize(decoded_file);
                            original_size += decoded_size;
                            fmt::print("  解码后文件: decoded_{}.txt - 大小: {} bytes\n", filename, decoded_size);
                            
                            // 清理解码文件
                            fs::remove(decoded_file);
                        } catch (const std::exception& e) {
                            fmt::print("  解码文件 {} 失败: {}\n", filename, e.what());
                        }
                    }
                }
            }
        } catch (const std::exception& e) {
            fmt::print("读取目录失败: {}\n", e.what());
        }
        
        // 计算真实的压缩率
        double compression_ratio = original_size > 0 ? (double)original_size / compressed_size : 0;
        double space_saving = original_size > 0 ? (1.0 - (double)compressed_size / original_size) * 100.0 : 0;
        double logs_per_second = logs_per_test / (duration / 1000.0);
        
        fmt::print("\n测试结果:\n");
        fmt::print("  日志条数: {}\n", logs_per_test);
        fmt::print("  文件数量: {}\n", file_count);
        fmt::print("  压缩后大小: {} bytes ({:.2f} KB)\n", compressed_size, compressed_size / 1024.0);
        fmt::print("  原始数据大小: {} bytes ({:.2f} KB)\n", original_size, original_size / 1024.0);
        fmt::print("  真实压缩比: {:.2f}x\n", compression_ratio);
        fmt::print("  空间节省: {:.1f}%\n", space_saving);
        fmt::print("  写入耗时: {} ms\n", duration);
        fmt::print("  写入速度: {:.2f} 条/秒\n", logs_per_second);
    }
}
