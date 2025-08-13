#pragma once

#include <string>
#include "effective_msg.pb.h"

const char* GetLevelStr(int32_t level);

class SimpleFormatter {
public:
  void SetPattern(std::string pattern);

  void Format(const EffectiveMsg& msg, std::string& dest) const;
private:
  std::string pattern_;
};
