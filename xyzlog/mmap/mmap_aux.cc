#include "mmap_aux.h"

#include <cstring>

#include "utils/file_util.h"
#include "utils/sys_util.h"

namespace xyzlog {
MmapAux::MmapAux(fpath file_path) : path_(file_path) {
  size_t file_size = GetFileSize(file_path);
  size_t capacity_to_reserve =
      GetAlignedCapacity_(std::max(file_size, kDefaultCapacity));

  Reserve_(capacity_to_reserve);
  if (header_->magic != kMagic) {
    header_->magic = kMagic;
    header_->size = 0;
  }
}

void MmapAux::Push(const void* data, size_t size) {
  size_t new_size = Size() + size;
  CheckAndExpand_(new_size);
  memcpy(Data() + Size(), data, size);
  header_->size = new_size;
}

void MmapAux::Resize(size_t size) { header_->size = size; }

uint8_t* MmapAux::Data() const {
  return static_cast<uint8_t*>(data_) + sizeof(Header);
}

size_t MmapAux::Size() const { return static_cast<size_t>(header_->size); }

void MmapAux::Clear() { header_->size = 0; }

double MmapAux::GetRatio() const {
  return static_cast<double>(Size()) / (capacity_ - sizeof(Header));
}

size_t MmapAux::Capacity() const { return capacity_; }

void MmapAux::Reserve_(size_t size) {
  if (size <= capacity_) {
    return;
  }
  // 容量不够, 扩大文件，重新映射

  if (data_) {
    Unmap_();
  }
  Mmap_(size);

  capacity_ = size;
  header_ = static_cast<Header*>(data_);
}

size_t MmapAux::GetAlignedCapacity_(size_t size) {
  static size_t page_size = 0;
  if (page_size == 0) {
    page_size = GetSysPageSize();
  }
  return (size + page_size - 1) / page_size * page_size;
}

void MmapAux::CheckAndExpand_(size_t new_size) {
  new_size = new_size + sizeof(Header);
  if (new_size <= capacity_) {
    return;
  }
  // 二倍扩容
  size_t capacity_to_reserve = capacity_;
  while (capacity_to_reserve < new_size) {
    capacity_to_reserve *= 2;
  }
  Reserve_(capacity_to_reserve);
}
}  // namespace xyzlog