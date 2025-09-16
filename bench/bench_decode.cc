#include "decode.h"
#include "utils/file_util.h"
#include "defer.h"
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include <random>
#include <memory>
#include <thread>
#include "fmt/core.h"
#include "sinks/effective_sink.h"
#include "log_handle.h"
#include "logger.h"

using namespace xyzlog;
namespace fs = std::filesystem;

// 随机数生成器
bool g_random_initialized = false;
std::mt19937 g_random_engine;

void InitRandom() {
    if (!g_random_initialized) {
        auto seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        g_random_engine.seed(static_cast<unsigned int>(seed));
        g_random_initialized = true;
    }
}

// 生成真实的日志消息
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

// 从文件中读取密钥对
std::pair<std::vector<unsigned char>, std::vector<unsigned char>> GetKeyPair() {
    std::ifstream ifs("C:\\ceshi\\server_key.bin", std::ios::binary);
    if (!ifs.is_open()) {
        fmt::print(stderr, "Error: Cannot open key file C:\\ceshi\\server_key.bin\n");
        abort();
    }
    DEFER { ifs.close(); };

    std::vector<unsigned char> server_pub_key(65);
    std::vector<unsigned char> server_priv_key(32);

    ifs.read(reinterpret_cast<char*>(server_pub_key.data()), server_pub_key.size());
    if (ifs.gcount() != 65) {
        fmt::print(stderr, "Error: Failed to read the complete server public key.\n");
        abort();
    }

    ifs.read(reinterpret_cast<char*>(server_priv_key.data()), server_priv_key.size());
    if (ifs.gcount() != 32) {
        fmt::print(stderr, "Error: Failed to read the complete server private key.\n");
        abort();
    }

    return {server_pub_key, server_priv_key};
}

// 生成测试日志
void generateTestLogs(const std::vector<unsigned char>& server_pub_key) {
    fmt::print("=== 生成测试日志 ===\n");
    
    // 清理并创建日志目录
    fs::path log_dir = "C:\\ceshi\\log";
    if (fs::exists(log_dir)) {
        fs::remove_all(log_dir);
    }
    fs::create_directories(log_dir);
    
    // 创建日志sink
    auto sink_ptr = std::make_shared<EffectiveSink>(
        log_dir.string(), 
        "test", 
        server_pub_key, 
        std::chrono::minutes(5),  // 5分钟轮转
        megabytes(10),           // 10MB文件大小
        megabytes(100)           // 100MB总大小限制
    );
    
    auto log_handle_ptr = std::make_shared<LogHandle>(sink_ptr);
    log_handle_ptr->SetLevel(LogLevel::kInfo);
    
    // 生成测试日志
    const int log_count = 50000;  // 生成5万条日志
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < log_count; ++i) {
        std::string realistic_msg = GenerateRealisticLogMessage(i);
        log_handle_ptr->Log(LogLevel::kInfo, "{}", realistic_msg);
        
        // 每1万条显示进度
        if ((i + 1) % 10000 == 0) {
            fmt::print("已生成 {} 条日志...\n", i + 1);
        }
    }
    
    // 强制刷新日志
    log_handle_ptr->FlushWithSync();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    fmt::print("生成 {} 条日志完成，耗时: {} ms\n", log_count, duration);
    fmt::print("日志文件保存在: {}\n\n", log_dir.string());
}

void benchmarkDecodeSpeed(const std::vector<unsigned char>& server_pub_key, const std::vector<unsigned char>& server_priv_key) {
    fmt::print("=== 解码性能测试 ===\n");
    fs::path log_dir = "C:\\ceshi\\log";
    if (!fs::exists(log_dir)) {
        fmt::print("Log directory '{}' does not exist. Please run ceshi_log_speed first to generate logs.\n", log_dir.string());
        return;
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(log_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".log") {
            files.push_back(entry.path());
        }
    }
    if (files.empty()) {
        fmt::print("No log files found in '{}'.\n", log_dir.string());
        return;
    }

    fs::path output_dir = "C:\\ceshi\\decoded_logs";
    fs::create_directories(output_dir);

    LogDecoder decoder(server_priv_key, server_pub_key);
    long long total_log_count = 0;
    long long total_decoded_bytes = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& file_path : files) {
        try {
            // 为每个输入文件创建对应的输出文件
            fs::path output_path = output_dir / (file_path.filename().string() + ".decoded");
            decoder.DecodeFile(file_path, output_path);
            // 获取解码文件的大小作为解码字节数
            total_decoded_bytes += fs::file_size(output_path);
        } catch (const std::exception& e) {
            fmt::print(stderr, "Error decoding file {}: {}\n", file_path.string(), e.what());
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    double logs_per_second = (duration > 0) ? (total_log_count / (duration / 1000.0)) : 0;

    fmt::print("解码 {} 个文件, 总解码字节数: {} bytes, 耗时: {} ms\n", files.size(), total_decoded_bytes, duration);
    double bytes_per_second = (duration > 0) ? (total_decoded_bytes / (duration / 1000.0)) : 0;
    fmt::print("每秒可解码字节数: {:.2f} bytes/s\n", bytes_per_second);
}

int main() {
    try {
        auto [server_pub_key, server_priv_key] = GetKeyPair();
        
        // 先生成测试日志
        generateTestLogs(server_pub_key);
        
        // 等待一下确保文件写入完成
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        // 然后进行解压性能测试
        benchmarkDecodeSpeed(server_pub_key, server_priv_key);
    } catch (const std::exception& e) {
        fmt::print(stderr, "An unexpected error occurred: {}\n", e.what());
        return 1;
    } catch (...) {
        fmt::print(stderr, "An unknown error occurred.\n");
        return 1;
    }

    return 0;
}