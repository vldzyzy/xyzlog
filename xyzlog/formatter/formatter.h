#pragma once

#include "log_msg.h"

namespace xyzlog {

class Formatter {
 public:
  virtual ~Formatter() = default;
  virtual void Format(const LogMsg& msg, MemoryBuf* dest) = 0;
};

}  // namespace xyzlog