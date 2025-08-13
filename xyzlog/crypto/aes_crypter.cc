#include "aes_crypter.h"

#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <stdexcept>

#include "internal_log.h"

namespace xyzlog {
namespace crypto {

AesGcmCrypter::AesGcmCrypter(CryptoBuffer key) : key_(std::move(key)) {
  if (key_.size() != KEY_SIZE) {
    throw std::invalid_argument("Key size must be 16 bytes");
  }
}

size_t AesGcmCrypter::Encrypt(const unsigned char* plaintext,
                              size_t plaintext_size, unsigned char* output_blob,
                              const CryptoBuffer& associated_data) const {
  // 创建并初始化上下文
  auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>(
      EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
  if (!ctx) {
    ERR_print_errors_fp(stderr);
    return 0;
  }

  // 生成随机的的IV
  unsigned char* iv_ptr = output_blob;
  if (RAND_bytes(iv_ptr, IV_SIZE) != 1) {
    ERR_print_errors_fp(stderr);
    return 0;
  }

  // 初始化加密操作
  if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_128_gcm(), nullptr, key_.data(),
                         iv_ptr) != 1) {
    ERR_print_errors_fp(stderr);
    return 0;
  }

  // 提供关联数据
  if (!associated_data.empty()) {
    int len = 0;
    if (EVP_EncryptUpdate(ctx.get(), nullptr, &len, associated_data.data(),
                          associated_data.size()) != 1) {
      ERR_print_errors_fp(stderr);
      return 0;
    }
  }

  // 加密明文
  unsigned char* ciphertext_ptr = output_blob + IV_SIZE;
  int len = 0;
  if (EVP_EncryptUpdate(ctx.get(), ciphertext_ptr, &len, plaintext,
                        plaintext_size) != 1) {
    ERR_print_errors_fp(stderr);
    return 0;
  }
  int ciphertext_len = len;

  // 结束加密操作
  if (EVP_EncryptFinal_ex(ctx.get(), ciphertext_ptr + len, &len) != 1) {
    ERR_print_errors_fp(stderr);
    return 0;
  }
  ciphertext_len += len;

  // 获取认证标签 (Tag)
  unsigned char* tag_ptr = ciphertext_ptr + ciphertext_len;
  if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, TAG_SIZE, tag_ptr) !=
      1) {
    ERR_print_errors_fp(stderr);
    return 0;
  }

  // 输出长度: [IV] + [Ciphertext] + [Tag]
  return ciphertext_len + IV_SIZE + TAG_SIZE;
}

CryptoBuffer AesGcmCrypter::Encrypt(const CryptoBuffer& plaintext,
                                    const CryptoBuffer& associated_data) const {
  CryptoBuffer output(plaintext.size() + IV_SIZE + TAG_SIZE);
  size_t result_size = Encrypt(plaintext.data(), plaintext.size(),
                               output.data(), associated_data);

  if (result_size == 0) {
    return {};
  }
  output.resize(result_size);
  return output;
}

size_t AesGcmCrypter::Decrypt(const unsigned char* ciphertext_blob,
                              size_t blob_size, unsigned char* plaintext,
                              const CryptoBuffer& associated_data) const {
  if (blob_size < IV_SIZE + TAG_SIZE) {
    LOG_ERROR("Ciphertext blob is too small");
    return 0;
  }
  // 从输入中分离IV, 密文, Tag
  const unsigned char* iv_ptr = ciphertext_blob;
  const unsigned char* tag_ptr = ciphertext_blob + blob_size - TAG_SIZE;
  const unsigned char* ciphertext_ptr = ciphertext_blob + IV_SIZE;

  auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)>(
      EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free);
  if (!ctx) {
    ERR_print_errors_fp(stderr);
    return 0;
  }

  if (EVP_DecryptInit_ex(ctx.get(), EVP_aes_128_gcm(), nullptr, key_.data(),
                         iv_ptr) != 1) {
    // 密钥无效、IV长度错误
    ERR_print_errors_fp(stderr);
    return 0;
  }

  if (!associated_data.empty()) {
    int len = 0;
    if (EVP_DecryptUpdate(ctx.get(), nullptr, &len, associated_data.data(),
                          associated_data.size()) != 1) {
      ERR_print_errors_fp(stderr);
      return 0;
    }
  }

  const size_t ciphertext_size = blob_size - IV_SIZE - TAG_SIZE;
  int len = 0;
  if (EVP_DecryptUpdate(ctx.get(), plaintext, &len, ciphertext_ptr,
                        ciphertext_size) != 1) {
    // 密文无效、缓冲不足
    ERR_print_errors_fp(stderr);
    return 0;
  }
  int plaintext_len = len;

  if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, TAG_SIZE,
                          const_cast<Byte*>(tag_ptr)) != 1) {
    // TAG格式不对
    ERR_print_errors_fp(stderr);
    return 0;
  }

  // 结束解密操作。
  if (EVP_DecryptFinal_ex(ctx.get(), plaintext + len, &len) <= 0) {
    // TAG认证错误
    ERR_print_errors_fp(stderr);
    return 0;
  }
  plaintext_len += len;

  return plaintext_len;
}

CryptoBuffer AesGcmCrypter::Decrypt(const CryptoBuffer& ciphertext_blob,
                                    const CryptoBuffer& associated_data) const {
  return Decrypt(ciphertext_blob.data(), ciphertext_blob.size(),
                 associated_data);
}

CryptoBuffer AesGcmCrypter::Decrypt(const unsigned char* ciphertext_blob,
                                    size_t blob_size,
                                    const CryptoBuffer& associated_data) const {
  if (blob_size < IV_SIZE + TAG_SIZE) {
    return {};
  }
  CryptoBuffer plaintext(blob_size - IV_SIZE - TAG_SIZE);
  size_t result_size =
      Decrypt(ciphertext_blob, blob_size, plaintext.data(), associated_data);

  if (result_size == 0) {
    return {};
  }
  plaintext.resize(result_size);
  return plaintext;
}

}  // namespace crypto
}  // namespace xyzlog