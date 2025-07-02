#pragma once

#include <filesystem>

namespace xyzlog {
size_t GetFileSize(const std::filesystem::path& file_path);
}  // namespace xyzlog