#pragma once

#include "log_common.h"

namespace xyzlog {

struct LogMsg {
  LogMsg(SourceLocation loc, LogLevel lvl, StringView msg)
      : location(loc), level(lvl), message(msg) {}

  LogMsg(LogLevel lvl, StringView msg) : level(lvl), message(msg) {}

  LogMsg(const LogMsg&) = default;
  LogMsg& operator=(const LogMsg&) = default;

  SourceLocation location;
  LogLevel level;
  StringView message;
};

}  // namespace xyzlog