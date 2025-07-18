#include <Windows.h>

#include "utils/sys_util.h"


namespace xyzlog {
size_t GetSysPageSize() {
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  return info.dwPageSize;
}

uint64_t GetProcessId() {
  return static_cast<uint64_t>(GetCurrentProcessId());
}

uint64_t GetThreadId() {
  return static_cast<uint64_t>(GetCurrentThreadId());
}


}  // namespace xyzlog