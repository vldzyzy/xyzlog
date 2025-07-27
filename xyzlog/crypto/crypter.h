#pragma once

#include <optional>

#include "crypto_common.h"


namespace xyzlog {
namespace crypto {
class Crypter {
 public:
  virtual ~Crypter() = default;

  virtual std::optional<CryptoBuffer> Encrypt(
      const CryptoBuffer& plaintext,
      const CryptoBuffer& associated_data = {}) const = 0;

  virtual std::optional<CryptoBuffer> Decrypt(
      const CryptoBuffer& ciphertext,
      const CryptoBuffer& associated_data = {}) const = 0;
};

}  // namespace crypto
}  // namespace xyzlog