#include <filesystem>
#include <fstream>
#include <numeric>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "mmap/mmap_aux.h"  // Assuming the MmapAux header is in this path


namespace fs = std::filesystem;
using namespace xyzlog;

class MmapAuxTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Create a unique directory for each test case to avoid conflicts.
    const auto* current_test_info =
        ::testing::UnitTest::GetInstance()->current_test_info();
    test_dir_ = fs::temp_directory_path() / "mmap_aux_tests" /
                current_test_info->name();
    fs::remove_all(test_dir_);  // Clean up from previous runs
    fs::create_directories(test_dir_);
    file_path_ = test_dir_ / "test_mmap.dat";
  }

  void TearDown() override {
    // Clean up the directory after the test.
    fs::remove_all(test_dir_);
  }

  // Helper to write raw data to a file to simulate corruption or pre-existing
  // state.
  void WriteRawFile(const fs::path& path, const std::vector<uint8_t>& data) {
    std::ofstream ofs(path, std::ios::binary);
    ofs.write(reinterpret_cast<const char*>(data.data()), data.size());
  }

  fs::path test_dir_;
  fs::path file_path_;
};

// Test that a new MmapAux instance is created correctly for a non-existent
// file.
TEST_F(MmapAuxTest, InitialCreation) {
  ASSERT_FALSE(fs::exists(file_path_));

  MmapAux mmap(file_path_);

  EXPECT_TRUE(fs::exists(file_path_));
  EXPECT_EQ(mmap.Size(), 0);
  EXPECT_TRUE(mmap.Empty());
  EXPECT_GT(mmap.Capacity(), 0);
}

// Test basic push and read functionality to ensure data integrity.
TEST_F(MmapAuxTest, PushAndRead) {
  MmapAux mmap(file_path_);
  std::string msg1 = "Hello, mmap!";
  std::string msg2 = "This is the second message.";

  // Push first message
  mmap.Push(msg1.data(), msg1.size());
  ASSERT_EQ(mmap.Size(), msg1.size());
  EXPECT_FALSE(mmap.Empty());
  EXPECT_EQ(0, memcmp(mmap.Data(), msg1.data(), msg1.size()));

  // Push second message
  mmap.Push(msg2.data(), msg2.size());
  ASSERT_EQ(mmap.Size(), msg1.size() + msg2.size());

  // Verify both messages are present and in order
  EXPECT_EQ(0, memcmp(mmap.Data(), msg1.data(), msg1.size()));
  EXPECT_EQ(0, memcmp(mmap.Data() + msg1.size(), msg2.data(), msg2.size()));
}

// Test that the memory-mapped file automatically expands when data exceeds its
// current capacity.
TEST_F(MmapAuxTest, AutomaticExpansion) {
  MmapAux mmap(file_path_);
  size_t initial_capacity = mmap.Capacity();

  // Create a data chunk that is guaranteed to be larger than the initial
  // capacity
  std::vector<int> large_data(initial_capacity, 0);
  std::iota(large_data.begin(), large_data.end(), 0);
  size_t large_data_size_bytes = large_data.size() * sizeof(int);

  // Push the large data, which should trigger an expansion
  mmap.Push(large_data.data(), large_data_size_bytes);

  EXPECT_GT(mmap.Capacity(), initial_capacity);
  ASSERT_EQ(mmap.Size(), large_data_size_bytes);
  EXPECT_EQ(0, memcmp(mmap.Data(), large_data.data(), large_data_size_bytes));
}

// Test that data persists after the MmapAux object is destroyed and can be
// recovered by a new instance.
TEST_F(MmapAuxTest, PersistenceAndRecovery) {
  std::string persistent_msg = "This data should survive.";

  // Scope 1: Create, write data, and destroy the object.
  {
    MmapAux mmap_writer(file_path_);
    mmap_writer.Push(persistent_msg.data(), persistent_msg.size());
    // mmap_writer goes out of scope, destructor is called.
  }

  // Scope 2: Create a new object pointing to the same file to test recovery.
  {
    MmapAux mmap_reader(file_path_);
    ASSERT_EQ(mmap_reader.Size(), persistent_msg.size());
    EXPECT_EQ(0, memcmp(mmap_reader.Data(), persistent_msg.data(),
                        persistent_msg.size()));
  }
}

// Test the Clear() functionality.
TEST_F(MmapAuxTest, Clear) {
  MmapAux mmap(file_path_);
  std::string msg = "This will be cleared.";
  mmap.Push(msg.data(), msg.size());
  ASSERT_EQ(mmap.Size(), msg.size());

  mmap.Clear();
  EXPECT_EQ(mmap.Size(), 0);
  EXPECT_TRUE(mmap.Empty());

  // Verify that new data can be written correctly after clearing.
  std::string new_msg = "Fresh start.";
  mmap.Push(new_msg.data(), new_msg.size());
  ASSERT_EQ(mmap.Size(), new_msg.size());
  EXPECT_EQ(0, memcmp(mmap.Data(), new_msg.data(), new_msg.size()));
}

// Test how the class handles a file with a corrupted header (e.g., wrong magic
// number).
TEST_F(MmapAuxTest, CorruptedFileHandling) {
  // Create a file with garbage data
  std::vector<uint8_t> garbage_data = {0x01, 0x02, 0x03, 0x04, 0x05,
                                       0x06, 0x07, 0x08, 0x09, 0x10};
  WriteRawFile(file_path_, garbage_data);

  // MmapAux should detect the corruption (bad magic number) and reset the file.
  MmapAux mmap(file_path_);

  EXPECT_EQ(mmap.Size(), 0)
      << "MmapAux should reset the size when the magic number is incorrect.";
  EXPECT_TRUE(mmap.Empty());
}
