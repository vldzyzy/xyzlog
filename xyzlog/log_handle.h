#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include "log_common.h"
#include "log_msg.h"


namespace xyzlog {

class LogSink;

class LogHandle {
 public:
  using LogSinkPtr = std::shared_ptr<LogSink>;
  using LogSinkPtrList = std::initializer_list<LogSinkPtr>;

  explicit LogHandle(LogSinkPtrList sinks);

  explicit LogHandle(LogSinkPtr sink);

  template <typename It>
  LogHandle(It begin, It end) : LogHandle(LogSinkPtrList(begin, end)) {}

  ~LogHandle() = default;

  LogHandle(const LogHandle&) = delete;
  LogHandle& operator=(const LogHandle&) = delete;

  void SetLevel(LogLevel level);

  LogLevel GetLevel() const;

  template <typename... Args>
  void Log(LogLevel level, SourceLocation loc, fmt::string_view fmt, const Args&... args) {
    Log_(level, loc, fmt, fmt::make_format_args(args...));
  }

  template <typename... Args>
  void Log(LogLevel level, fmt::string_view fmt, const Args&... args) {
    Log_(level, {}, fmt, fmt::make_format_args(args...));
  }

  void Flush();

  void FlushWithSync();

 private:
  void Log_(LogLevel level, SourceLocation loc, fmt::string_view fmt, fmt::format_args args);

  bool ShouldLog_(LogLevel level) const noexcept;

  void SinkIt_(const LogMsg& msg);

 private:
  std::atomic<LogLevel> level_;
  std::vector<LogSinkPtr> sinks_;
};

}  // namespace xyzlog
