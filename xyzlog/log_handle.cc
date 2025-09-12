#include "log_handle.h"

#include "sinks/sink.h"
#include "sinks/effective_sink.h"
#include <iterator>


namespace xyzlog {

LogHandle::LogHandle(LogSinkPtrList sinks)
    : level_(LogLevel::kInfo), sinks_(sinks) {}

LogHandle::LogHandle(LogSinkPtr sink)
    : level_(LogLevel::kInfo), sinks_{std::move(sink)} {}

void LogHandle::SetLevel(LogLevel level) { level_.store(level); }

LogLevel LogHandle::GetLevel() const { return level_.load(); }

void LogHandle::Log_(LogLevel level, SourceLocation loc, fmt::string_view fmt, fmt::format_args args) {
  if (ShouldLog_(level)) {
    fmt::memory_buffer buffer;
    fmt::vformat_to(std::back_inserter(buffer), fmt, args);

    LogMsg msg(loc, level, StringView(buffer.data(), buffer.size()));
    SinkIt_(msg);
  }
}

void LogHandle::Flush() {
  for (auto& sink : sinks_) {
    sink->Flush();
  }
}

void LogHandle::FlushWithSync() {
  for (auto& sink : sinks_) {
    // 尝试转换为EffectiveSink并调用FlushWithSync
    if (auto effective_sink = std::dynamic_pointer_cast<EffectiveSink>(sink)) {
      effective_sink->FlushWithSync();
    } else {
      sink->Flush();
    }
  }
}

bool LogHandle::ShouldLog_(LogLevel level) const noexcept {
  return level >= level_ && !sinks_.empty();
}

void LogHandle::SinkIt_(const LogMsg& msg) {
  for (auto& sink : sinks_) {
    sink->Log(msg);
  }
}

}  // namespace xyzlog