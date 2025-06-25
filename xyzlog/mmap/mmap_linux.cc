#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "mmap_aux.h"

namespace xyzlog {
void MmapAux::Mmap_(size_t size) {
  int fd = open(path_.c_str(), O_RDWR | O_CREAT, 0777);
  if (fd == -1) {
    perror("open");
    exit(1);
  }
  // 增加文件大小, 对齐mmap
  if (ftruncate(fd, size) == -1) {
    perror("ftruncate");
    exit(1);
  }
  data_ = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (data_ == MAP_FAILED) {
    perror("mmap");
    exit(1);
  }
  // 映射后可以释放文件描述符
  close(fd);
}

void MmapAux::Unmap_() {
  if (munmap(data_, capacity_) != 0) {
    perror("unmap");
    exit(1);
  }
  data_ = nullptr;
}

void MmapAux::Sync_() {
  if (msync(data_, capacity_, MS_SYNC) == -1) {
    perror("msync");
  }
}
}  // namespace xyzlog