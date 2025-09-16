#include "decode.h"
#include "utils/file_util.h"
#include "defer.h"
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include "fmt/core.h"

using namespace xyzlog;
namespace fs = std::filesystem;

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