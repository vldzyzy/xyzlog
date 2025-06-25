#include <Windows.h>

#include "utils/sys_util.h"


namespace xyzlog {
size_t GetSysPageSize() {
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  return info.dwPageSize;
}

}  // namespace xyzlog