#pragma once
#include <optional>

#include "crypto_common.h"
#include <openssl/evp.h>

namespace xyzlog {
namespace crypto {

// ECDH密钥对
class EcdhKey {
 public:
  // 从curve_name生成一个ECDH密钥对
  explicit EcdhKey(const std::string& curve_name = "P-256");

  // 禁用拷贝，允许移动
  EcdhKey(EcdhKey&&) noexcept = default;
  EcdhKey& operator=(EcdhKey&&) noexcept = default;

  // 导出公钥
  CryptoBuffer ExportPulicKey() const;

  // 与对方的公钥计算共享密钥
  std::optional<CryptoBuffer> DeriveSharedSecret(
      const CryptoBuffer& peer_public_key) const;

 private:
  std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> pkey_{nullptr,
                                                            &EVP_PKEY_free};
};

}  // namespace crypto
}  // namespace xyzlog