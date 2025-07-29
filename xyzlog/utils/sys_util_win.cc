#include <Windows.h>

#include "utils/sys_util.h"


namespace xyzlog {
size_t GetSysPageSize() {
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  return info.dwPageSize;
}

uint32_t GetProcessId() {
  return static_cast<uint32_t>(GetCurrentProcessId());
}

uint32_t GetThreadId() {
  return static_cast<uint32_t>(GetCurrentThreadId());
}


}  // namespace xyzlog