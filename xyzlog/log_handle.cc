#include "log_handle.h"
#include "sinks/sink.h"

namespace xyzlog {

LogHandle::LogHandle(LogSinkPtrList sinks) : level_(LogLevel::kInfo), sinks_(sinks) {}

LogHandle::LogHandle(LogSinkPtr sink) : level_(LogLevel::kInfo), sinks_{std::move(sink)} {}

void LogHandle::SetLevel(LogLevel level) {
    level_.store(level);
}

LogLevel LogHandle::GetLevel() const {
    return level_.load();
}

void LogHandle::Log(LogLevel level, SourceLocation loc, StringView message) {
    if (ShouldLog_(level)) {
        LogMsg msg(loc, level, message);
        Log_(msg);
    }
}

bool LogHandle::ShouldLog_(LogLevel level) const noexcept {
        return level >= level_ && !sinks_.empty();
}

void LogHandle::Log_(const LogMsg& msg) {
    for (auto& sink : sinks_) {
        sink->Log(msg);
    }
}

}