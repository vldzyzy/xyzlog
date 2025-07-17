#pragma once

#include "log_msg.h"
#include "log_common.h"
#include <memory>
#include <vector>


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

    void Log(LogLevel level, SourceLocation loc, StringView message);

private:
    bool ShouldLog_(LogLevel level) const noexcept;

    void Log_(const LogMsg& msg);

private:
    std::atomic<LogLevel> level_;
    std::vector<LogSinkPtr> sinks_;
};

}
