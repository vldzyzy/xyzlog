#pragma once

#include "formatter.h"

namespace xyzlog {

class EffectiveFormatter : public Formatter {
 public:
  void Format(const LogMsg& msg, MemoryBuf* dest) override;
};

}  // namespace xyzlog