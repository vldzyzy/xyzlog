#include "ecdh_key.h"

#include <openssl/core_names.h>
#include <openssl/ec.h>
#include <openssl/err.h>
#include <openssl/x509.h>

#include "internal_log.h"

namespace xyzlog {
namespace crypto {

EcdhKey::EcdhKey(const std::string& curve_name) {
  // 创建密钥生成上下文
  auto pkey_ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new_id(EVP_PKEY_EC, nullptr), &EVP_PKEY_CTX_free);
  if (!pkey_ctx) {
    ThrowOpensslError("EVP_PKEY_CTX_new_id failed");
  }
  // 初始化密钥生成模式
  if (EVP_PKEY_keygen_init(pkey_ctx.get()) <= 0) {
    ThrowOpensslError("EVP_PKEY_keygen_init failed");
  }

  // 设置椭圆曲线
  OSSL_PARAM params[] = {
      OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME,
                                       const_cast<char*>(curve_name.data()), 0),
      OSSL_PARAM_construct_end()};
  if (EVP_PKEY_CTX_set_params(pkey_ctx.get(), params) <= 0) {
    ThrowOpensslError("EVP_PKEY_CTX_set_params failed");
  }

  // 生成密钥对，返回由unique_ptr管理的密钥对
  EVP_PKEY* raw_pkey = nullptr;
  if (EVP_PKEY_generate(pkey_ctx.get(), &raw_pkey) <= 0) {
    ThrowOpensslError("EVP_PKEY_generate failed");
  }
  pkey_.reset(raw_pkey);
}

CryptoBuffer EcdhKey::ExportPulicKey() const {
  if (!pkey_) {
    LOG_ERROR("Invalid EVP_PKEY input");
    return {};
  }
  Byte* raw_pub = nullptr;
  int pub_len = i2d_PUBKEY(pkey_.get(), &raw_pub);
  if (pub_len <= 0) {
    ERR_print_errors_fp(stderr);
    return {};
  }
  CryptoBuffer result(raw_pub, raw_pub + pub_len);
  OPENSSL_free(raw_pub);
  return result;
}

std::optional<CryptoBuffer> EcdhKey::DeriveSharedSecret(
    const CryptoBuffer& peer_key) const {
  if (!pkey_ || peer_key.empty()) {
    LOG_ERROR("Invalid local or peer key");
    return std::nullopt;
  }

  // 将 peer_key 转换为 临时EVP_PKEY
  const unsigned char* raw_pub = peer_key.data();
  EVP_PKEY* peer_raw_pkey = d2i_PUBKEY(nullptr, &raw_pub, peer_key.size());
  if (!peer_raw_pkey) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  auto peer_pkey = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>(
      peer_raw_pkey, &EVP_PKEY_free);

  // 创建派生ctx
  auto derive_ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new(pkey_.get(), nullptr), &EVP_PKEY_CTX_free);
  if (!derive_ctx) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 初始化派生模式
  if (EVP_PKEY_derive_init(derive_ctx.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 设置对方公钥
  if (EVP_PKEY_derive_set_peer(derive_ctx.get(), peer_pkey.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 获取共享密钥长度
  size_t shared_len = 0;
  if (EVP_PKEY_derive(derive_ctx.get(), nullptr, &shared_len) <= 0) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  // 获取共享密钥
  CryptoBuffer shared(shared_len);
  if (EVP_PKEY_derive(derive_ctx.get(), shared.data(), &shared_len) <= 0) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  shared.resize(shared_len);
  return shared;
}

}  // namespace crypto
}  // namespace xyzlog