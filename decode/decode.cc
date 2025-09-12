#include "decode.h"

#include <fmt/chrono.h>
#include <fmt/format.h>

#include <fstream>
#include <iostream>

#include "compress/zstd_compress.h"
#include "compress/zlib_compress.h"
#include "crypto/aes_crypter.h"
#include "crypto/kdf.h"
#include "internal_log.h"

LogDecoder::LogDecoder(const std::vector<unsigned char>& server_private_key,
                       const std::vector<unsigned char>& server_public_key) {
  ecdh_key_ =
      std::make_unique<crypto::EcdhKey>(server_private_key, server_public_key);
  // LOG_DEBUG("服务端公钥： {}", crypto::BinToHex(server_public_key));

  formatter_ = std::make_unique<SimpleFormatter>();
  formatter_->SetPattern("[%l][%D:%M][%p:%t][%F:%f:%#]%v");
  decompressor_ = std::make_unique<compress::ZstdCompressor>();
  // decompressor_ = std::make_unique<compress::ZlibCompressor>();
  decompressor_->Init(compress::Mode::kDecompress);
}

void LogDecoder::SetPattern(std::string pattern) {
  formatter_->SetPattern(std::move(pattern));
}

void LogDecoder::DecodeFile(const fs::path& input_path,
                            const fs::path& output_path) {
  auto file_buffer = ReadFile_(input_path);
  std::ofstream ofs(output_path, std::ios::binary);

  size_t offset = 0;
  while (offset < file_buffer.size()) {
    auto chunk_header_ptr =
        reinterpret_cast<ChunkHeader*>(file_buffer.data() + offset);
    if (chunk_header_ptr->magic != ChunkHeader::kMagic) {
      throw std::runtime_error("invalid chunk");
    }
    auto client_pub_key = std::vector<unsigned char>(
        chunk_header_ptr->pub_key,
        chunk_header_ptr->pub_key + crypto::EcdhKey::kPublicKeySize);

    offset += sizeof(ChunkHeader);

    DecodeChunk_(file_buffer.data() + offset, chunk_header_ptr->size,
                 client_pub_key, ofs);
    offset += chunk_header_ptr->size;
  }
}

void LogDecoder::DecodeChunk_(unsigned char* chunk_data, size_t chunk_size,
                              const std::vector<unsigned char>& client_pub_key,
                              std::ofstream& ofs) {
  if (!client_pub_key_.has_value() || client_pub_key != *client_pub_key_) {
    client_pub_key_.emplace(client_pub_key);
    // LOG_DEBUG("客户端公钥： {}", crypto::BinToHex(*client_pub_key_));
    auto shared_secret = ecdh_key_->DeriveSharedSecret(*client_pub_key_);
    if (shared_secret.empty()) {
      throw std::runtime_error(
          "LogDecoder::DecodeChunk_: DeriveSharedSecret failed");
    }
    auto shared_key = crypto::Hkdf(shared_secret, kHkdfSalt, kHkdfInfo,
                                   crypto::AesGcmCrypter::KEY_SIZE);
    if (shared_key.empty()) {
      throw std::runtime_error("LogDecoder::DecodeChunk_: Hkdf failed");
    }
    crypter_ = std::make_unique<crypto::AesGcmCrypter>(shared_key);
    // LOG_DEBUG("解密密钥： {}", crypto::BinToHex(shared_key));
  }
  decompressor_->ResetDecompress();
  size_t offset = 0;
  while (offset < chunk_size) {
    auto item_header_ptr = reinterpret_cast<ItemHeader*>(chunk_data + offset);
    if (item_header_ptr->magic != ItemHeader::kMagic) {
      throw std::runtime_error("LogDecoder::DecodeChunk_: invalid item");
    }
    offset += sizeof(ItemHeader);

    DecodeItem_(chunk_data + offset, item_header_ptr->size, ofs);
    offset += item_header_ptr->size;
  }
}

void LogDecoder::DecodeItem_(unsigned char* item_data, size_t item_size,
                             std::ofstream& ofs) {
  auto decrypted_data = crypter_->Decrypt(item_data, item_size);
  // LOG_DEBUG("解密前的密文： {}", crypto::BinToHex(std::vector<unsigned
  // char>(item_data, item_data + item_size))); LOG_DEBUG("解密后的密文： {}",
  // crypto::BinToHex(decrypted_data));
  if (decrypted_data.empty()) {
    throw std::runtime_error(
        "LogDecoder::DecodeItem_: Decrypt failed. Possibly incorrect key or "
        "corrupted data.");
  }

  auto decompressed_data =
      decompressor_->Decompress(decrypted_data.data(), decrypted_data.size());
  if (decompressed_data.empty()) {
    throw std::runtime_error(
        "LogDecoder::DecodeItem_: Decompress failed. Possibly corrupted data.");
  }

  EffectiveMsg msg;
  if (!msg.ParseFromString(decompressed_data)) {
    throw std::runtime_error(
        "LogDecoder::DecodeItem_: ParseFromString failed. Possibly corrupted "
        "data.");
  }

  std::string final_output;
  formatter_->Format(msg, final_output);
  ofs << final_output << '\n';
}

std::vector<unsigned char> LogDecoder::ReadFile_(const fs::path& file_path) {
  std::ifstream ifs(file_path, std::ios::binary | std::ios::ate);
  if (!ifs) {
    throw std::runtime_error("open file: " + file_path.string() + " failed");
  }

  auto size = ifs.tellg();
  std::vector<unsigned char> buffer(size);
  ifs.seekg(0, std::ios::beg);
  ifs.read(reinterpret_cast<char*>(buffer.data()), size);
  return buffer;
}