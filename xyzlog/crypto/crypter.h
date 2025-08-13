#pragma once

#include "crypto_common.h"

namespace xyzlog {
namespace crypto {
class Crypter {
 public:
  virtual ~Crypter() = default;

  virtual CryptoBuffer Encrypt(
      const CryptoBuffer& plaintext,
      const CryptoBuffer& associated_data = {}) const = 0;

  virtual CryptoBuffer Decrypt(
      const CryptoBuffer& ciphertext,
      const CryptoBuffer& associated_data = {}) const = 0;

  virtual CryptoBuffer Decrypt(
      const unsigned char* ciphertext_blob, size_t blob_size,
      const CryptoBuffer& associated_data = {}) const = 0;

  virtual size_t Encrypt(const unsigned char* plaintext, size_t plaintext_size,
                         unsigned char* output_blob,
                         const CryptoBuffer& associated_data = {}) const = 0;

  virtual size_t Decrypt(const unsigned char* ciphertext_blob, size_t blob_size,
                         unsigned char* plaintext,
                         const CryptoBuffer& associated_data = {}) const = 0;
};
}  // namespace crypto
}  // namespace xyzlog