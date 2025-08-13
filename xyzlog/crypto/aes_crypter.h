#pragma once

#include "crypter.h"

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

  // 加密输出：[IV][密文][Tag] 返回加密数据的长度
  size_t Encrypt(const unsigned char* plaintext, size_t plaintext_size,
                 unsigned char* output_blob,
                 const CryptoBuffer& associated_data = {}) const override;

  size_t Decrypt(const unsigned char* ciphertext_blob, size_t blob_size,
                 unsigned char* plaintext,
                 const CryptoBuffer& associated_data = {}) const override;

  CryptoBuffer Encrypt(const CryptoBuffer& plaintext,
                       const CryptoBuffer& associated_data = {}) const override;

  CryptoBuffer Decrypt(const CryptoBuffer& ciphertext_blob,
                       const CryptoBuffer& associated_data = {}) const override;

  CryptoBuffer Decrypt(const unsigned char* ciphertext_blob, size_t blob_size,
                       const CryptoBuffer& associated_data = {}) const override;

  static constexpr size_t GetEncryptedSize(size_t plaintext_size) {
    return plaintext_size + IV_SIZE + TAG_SIZE;
  }

  static constexpr size_t GetDecryptedSize(size_t blob_size) {
    if (blob_size < IV_SIZE + TAG_SIZE) {
      return 0;
    }
    return blob_size - IV_SIZE - TAG_SIZE;
  }

 public:
  // AES-128-GCM的常量定义
  static constexpr size_t KEY_SIZE = 16;
  static constexpr size_t IV_SIZE = 12;  // GCM模式推荐的IV长度
  static constexpr size_t TAG_SIZE = 16;

 private:
  CryptoBuffer key_;
};

}  // namespace crypto
}  // namespace xyzlog