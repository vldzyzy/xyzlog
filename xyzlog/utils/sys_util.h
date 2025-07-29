#pragma once

#include <cstdint>

namespace xyzlog {
size_t GetSysPageSize();

uint32_t GetProcessId();

uint32_t GetThreadId();
}