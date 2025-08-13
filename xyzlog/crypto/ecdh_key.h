#pragma once
#include <openssl/evp.h>

#include <optional>

#include "crypto_common.h"

namespace xyzlog {
namespace crypto {

// ECDH密钥对，EC, P-256
class EcdhKey {
 public:
  // 生成一个ECDH密钥对
  explicit EcdhKey();
  // 从已有密钥对初始化
  EcdhKey(const CryptoBuffer& private_key, const CryptoBuffer& public_key);

  // 禁用拷贝，允许移动
  EcdhKey(EcdhKey&&) noexcept = default;
  EcdhKey& operator=(EcdhKey&&) noexcept = default;

  // 导出公钥
  CryptoBuffer ExportPublicKey() const;
  // 导出私钥
  CryptoBuffer ExportPrivateKey() const;

  // 与对方的公钥计算共享密钥
  CryptoBuffer DeriveSharedSecret(const CryptoBuffer& peer_public_key) const;

 public:
  static constexpr size_t kPublicKeySize = 65;
  static constexpr size_t kPrivateKeySize = 32;

 private:
  std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> pkey_{nullptr,
                                                            &EVP_PKEY_free};
};

}  // namespace crypto
}  // namespace xyzlog