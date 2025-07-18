#include "default_formatter.h"
#include <fmt/chrono.h>
#include <fmt/core.h>
#include <chrono>
#include "utils/sys_util.h"

namespace xyzlog {
void DefaultFormatter::Format(const LogMsg& msg, MemoryBuf* dest) {
    constexpr std::string_view kLogLevelStr[] = {
        "TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"
    };

    const auto now = std::chrono::system_clock::now();
    fmt::format_to(
        std::back_inserter(*dest),
        "[{:%Y-%m-%d %T}] [{}] [{}:{}] [{}:{}] {}",
        now,
        kLogLevelStr[static_cast<int>(msg.level)],
        msg.location.file_name,
        msg.location.line,
        GetProcessId(),
        GetThreadId(),
        msg.message
    );
}
}