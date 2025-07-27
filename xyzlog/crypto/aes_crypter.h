#pragma once

#include "crypter.h"
#include "crypto_common.h"


namespace xyzlog {
namespace crypto {

/**
 * @brief 使用AES-128-GCM算法的AEAD加密器实现.
 *
 * GCM模式同时提供了数据的机密性、完整性和真实性。
 * 加密后的输出格式为：[IV (12字节)] + [密文] + [认证标签 (16字节)]
 */
class AesGcmCrypter final : public Crypter {
 public:
  /**
   * @brief 使用一个对称密钥构造加密器。
   * @param key 用于加密和解密的对称密钥。对于AES-128，必须是16字节。
   * 密钥通常由HKDF派生而来。
   */
  explicit AesGcmCrypter(CryptoBuffer key);

  /**
   * @brief 加密数据。
   * @param plaintext 要加密的明文。
   * @param associated_data (可选) 关联数据。
   * @return 成功则返回包含 [IV][密文][Tag]
   * 的CryptoBuffer，失败则返回std::nullopt。
   */
  std::optional<CryptoBuffer> Encrypt(
      const CryptoBuffer& plaintext,
      const CryptoBuffer& associated_data = {}) const override;

  /**
   * @brief 解密数据。
   * @param ciphertext 由Encrypt()函数生成的加密数据。
   * @param associated_data (可选) 与加密时使用的关联数据必须完全相同。
   * @return 成功则返回解密后的明文，如果认证失败或出错则返回std::nullopt。
   */
  std::optional<CryptoBuffer> Decrypt(
      const CryptoBuffer& ciphertext,
      const CryptoBuffer& associated_data = {}) const override;

  // AES-128-GCM的常量定义
  static constexpr size_t KEY_SIZE = 16;
  static constexpr size_t IV_SIZE = 12;  // GCM模式推荐的IV长度
  static constexpr size_t TAG_SIZE = 16;

 private:
  CryptoBuffer key_;
};

}  // namespace crypto
}  // namespace xyzlog