#include <unistd.h>

#include "sys_util.h"

namespace xyzlog {
size_t GetSysPageSize() { return getpagesize(); }
}  // namespace xyzlog