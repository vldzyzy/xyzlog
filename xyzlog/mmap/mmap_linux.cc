#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "mmap_aux.h"

namespace xyzlog {
bool MmapAux::Mmap_(size_t size) {
  int fd = open(path_.c_str(), O_RDWR | O_CREAT, 0777);
  if (fd == -1) {
    return false;
  }
  // 增加文件大小, 对齐mmap
  if (ftruncate(fd, size) == -1) {
    return false;
  }
  data_ = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (data_ == MAP_FAILED) {
    return false;
  }
  // 映射后可以释放文件描述符
  close(fd);
  return true;
}

bool MmapAux::Unmap_() {
  if (munmap(data_, capacity_) != 0) {
    return false;
  }
  data_ = nullptr;
  return true;
}

bool MmapAux::Sync() {
  if (msync(data_, capacity_, MS_SYNC) == -1) {
    return false;
  }
  return true;
}
}  // namespace xyzlog