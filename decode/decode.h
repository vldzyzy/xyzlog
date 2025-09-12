#include <filesystem>
#include <memory>
#include <optional>

#include "decode_formatter.h"
#include "sinks/effective_sink.h"


using namespace xyzlog;
using namespace xyzlog::detail;
namespace fs = std::filesystem;

class LogDecoder {
 public:
  explicit LogDecoder(const std::vector<unsigned char>& server_private_key,
                      const std::vector<unsigned char>& server_public_key);

  void DecodeFile(const fs::path& input_path, const fs::path& output_path);

  void SetPattern(std::string pattern);

 private:
  void DecodeChunk_(unsigned char* chunk_data, size_t chunk_size,
                    const std::vector<unsigned char>& client_pub_key,
                    std::ofstream& ofs);

  void DecodeItem_(unsigned char* item_data, size_t item_size,
                   std::ofstream& ofs);

  std::vector<unsigned char> ReadFile_(const fs::path& file_path);

 private:
  std::unique_ptr<crypto::EcdhKey> ecdh_key_;
  std::unique_ptr<SimpleFormatter> formatter_;
  std::unique_ptr<compress::Compressor> decompressor_;
  std::unique_ptr<crypto::Crypter> crypter_;
  std::optional<std::vector<unsigned char>> client_pub_key_;
};