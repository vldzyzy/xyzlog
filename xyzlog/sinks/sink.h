#include "log_common.h"

class LogSink {
public:
    virtual ~LogSink() = default;
    virtual void Log(const LogMsg& msg) = 0;

};