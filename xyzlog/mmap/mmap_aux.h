#include <filesystem>

namespace xyzlog {
class MmapAux {
 public:
  using fpath = std::filesystem::path;

  explicit MmapAux(fpath file_path);

  ~MmapAux() { Unmap_(); }

  MmapAux(MmapAux&&) = delete;
  MmapAux& operator=(MmapAux&&) = delete;

  void Resize(size_t size);

  uint8_t* Data() const;

  size_t Size() const;

  void Clear();

  void Push(const void* data, size_t size);

  double GetRatio() const;

  bool Empty() const { return Size() == 0; }

  size_t Capacity() const;

  bool Sync();

 private:
  static constexpr size_t kDefaultCapacity = 401 * 1024 * 1024;
  static constexpr uint32_t kMagic = 0xdeadbeef;

  // 标记 + 当前数据大小
  struct Header {
    uint32_t magic = kMagic;
    uint32_t size;
  };

 private:
  bool Mmap_(size_t size);

  bool Unmap_();

  void Reserve_(size_t size);

  static size_t GetAlignedCapacity_(size_t size);

  void CheckAndExpand_(size_t new_size);

 private:
  fpath path_;
  void* data_ = nullptr;  // mmap返回的地址
  size_t capacity_ = 0;
  Header* header_ = nullptr;  // 指向header的指针
};
}  // namespace xyzlog