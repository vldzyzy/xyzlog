#pragma once

#include "log_msg.h"
#include "formatter/formatter.h"

#include <memory>

namespace xyzlog {

class LogSink {
public:
    virtual ~LogSink() = default;
    virtual void Log(const LogMsg& msg) = 0;
    virtual void SetFormatter(std::unique_ptr<Formatter> formatter) = 0;
    virtual void Flush() {}
};

}