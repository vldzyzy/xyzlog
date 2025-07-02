#include <Windows.h>

#include "mmap/mmap_aux.h"


namespace xyzlog {
bool MmapAux::Mmap_(size_t size) {
  HANDLE file_handle =
      CreateFileW(path_.wstring().c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                  nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file_handle == INVALID_HANDLE_VALUE) {
    return false;
  }

  HANDLE mapping_handle = CreateFileMappingW(file_handle, nullptr,
                                             PAGE_READWRITE, 0, size, nullptr);
  if (mapping_handle == nullptr) {
    return false;
  }

  void* data = MapViewOfFile(mapping_handle, FILE_MAP_ALL_ACCESS, 0, 0, size);
  if (!data) {
    return false;
  }
  data_ = data;

  CloseHandle(mapping_handle);
  CloseHandle(file_handle);
  return true;
}

bool MmapAux::Unmap_() {
  if (!UnmapViewOfFile(data_)) {
    return false;
  }
  data_ = nullptr;
  return true;
}

bool MmapAux::Sync() {
  if (!FlushViewOfFile(data_, 0)) {
    return false;
  }
  return true;
}
}  // namespace xyzlog