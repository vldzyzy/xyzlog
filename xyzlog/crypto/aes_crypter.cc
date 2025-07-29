#include "aes_crypter.h"

#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <stdexcept>

namespace xyzlog {
namespace crypto {

AesGcmCrypter::AesGcmCrypter(CryptoBuffer key) : key_(std::move(key)) {
  if (key_.size() != KEY_SIZE) {
    throw std::invalid_argument("Key size must be 16 bytes");
  }
}

std::optional<CryptoBuffer> AesGcmCrypter::Encrypt(
    const CryptoBuffer& plaintext, const CryptoBuffer& associated_data) const {
  // 创建并初始化上下文
  auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>(
      EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
  if (!ctx) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 生成随机的的IV
  CryptoBuffer iv(IV_SIZE);
  if (RAND_bytes(iv.data(), iv.size()) != 1) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 初始化加密操作
  if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_128_gcm(), nullptr, key_.data(),
                         iv.data()) != 1) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 提供关联数据
  if (!associated_data.empty()) {
    int len = 0;
    if (EVP_EncryptUpdate(ctx.get(), nullptr, &len, associated_data.data(),
                          associated_data.size()) != 1) {
      ERR_print_errors_fp(stderr);
      return std::nullopt;
    }
  }

  // 加密明文
  CryptoBuffer ciphertext(plaintext.size());
  int len = 0;
  if (EVP_EncryptUpdate(ctx.get(), ciphertext.data(), &len, plaintext.data(),
                        plaintext.size()) != 1) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  int ciphertext_len = len;

  // 结束加密操作
  if (EVP_EncryptFinal_ex(ctx.get(), ciphertext.data() + len, &len) != 1) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  ciphertext_len += len;
  ciphertext.resize(ciphertext_len);

  // 获取认证标签 (Tag)
  CryptoBuffer tag(TAG_SIZE);
  if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, TAG_SIZE,
                          tag.data()) != 1) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 组合输出: [IV] + [Ciphertext] + [Tag]
  CryptoBuffer output;
  output.reserve(iv.size() + ciphertext.size() + tag.size());
  output.insert(output.end(), iv.begin(), iv.end());
  output.insert(output.end(), ciphertext.begin(), ciphertext.end());
  output.insert(output.end(), tag.begin(), tag.end());

  return output;
}

std::optional<CryptoBuffer> AesGcmCrypter::Decrypt(
    const CryptoBuffer& ciphertext_blob,
    const CryptoBuffer& associated_data) const {
  if (ciphertext_blob.size() < IV_SIZE + TAG_SIZE) {
    return std::nullopt;
  }
  // 从输入中分离IV, 密文, Tag
  CryptoBuffer iv(ciphertext_blob.begin(), ciphertext_blob.begin() + IV_SIZE);
  CryptoBuffer tag(ciphertext_blob.end() - TAG_SIZE, ciphertext_blob.end());
  CryptoBuffer ciphertext(ciphertext_blob.begin() + IV_SIZE,
                          ciphertext_blob.end() - TAG_SIZE);

  auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)>(
      EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free);
  if (!ctx) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  if (EVP_DecryptInit_ex(ctx.get(), EVP_aes_128_gcm(), nullptr, key_.data(),
                         iv.data()) != 1) {
    // 密钥无效、IV长度错误
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  if (!associated_data.empty()) {
    int len = 0;
    if (EVP_DecryptUpdate(ctx.get(), nullptr, &len, associated_data.data(),
                          associated_data.size()) != 1) {
      ERR_print_errors_fp(stderr);
      return std::nullopt;
    }
  }

  CryptoBuffer plaintext(ciphertext.size());
  int len = 0;
  if (EVP_DecryptUpdate(ctx.get(), plaintext.data(), &len, ciphertext.data(),
                        ciphertext.size()) != 1) {
    // 密文无效、缓冲不足
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  int plaintext_len = len;

  if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, TAG_SIZE,
                          const_cast<Byte*>(tag.data())) != 1) {
    // TAG格式不对
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 结束解密操作。
  if (EVP_DecryptFinal_ex(ctx.get(), plaintext.data() + len, &len) <= 0) {
    // TAG认证错误
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  plaintext_len += len;
  plaintext.resize(plaintext_len);

  return plaintext;
}

}  // namespace crypto
}  // namespace xyzlog