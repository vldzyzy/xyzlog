#pragma once

#include <cstdint>

namespace xyzlog {
size_t GetSysPageSize();

uint64_t GetProcessId();

uint64_t GetThreadId();
}