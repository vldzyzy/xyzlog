#include <Windows.h>

#include "mmap/mmap_aux.h"


namespace xyzlog {
void MmapAux::Mmap_(size_t size) {
  HANDLE file_handle =
      CreateFileW(path_.wstring().c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                  nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file_handle == INVALID_HANDLE_VALUE) {
    perror("CreateFileW");
    exit(1);
  }

  HANDLE mapping_handle = CreateFileMappingW(file_handle, nullptr,
                                             PAGE_READWRITE, 0, size, nullptr);
  if (mapping_handle == nullptr) {
    perror("mmap");
    exit(1);
  }

  void* data = MapViewOfFile(mapping_handle, FILE_MAP_ALL_ACCESS, 0, 0, size);
  if (!data) {
    perror("MapViewOfFile");
    exit(1);
  }
  data_ = data;

  CloseHandle(mapping_handle);
  CloseHandle(file_handle);
}

void MmapAux::Unmap_() {
  if (!UnmapViewOfFile(data_)) {
    perror("UnmapViewOfFile");
    exit(1);
  }
  data_ = nullptr;
}

void MmapAux::Sync_() {
  if (!FlushViewOfFile(data_, 0)) {
    perror("FlushViewOfFile");
  }
}
}  // namespace xyzlog