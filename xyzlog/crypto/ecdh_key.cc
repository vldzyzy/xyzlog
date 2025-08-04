#include "ecdh_key.h"

#include <openssl/core_names.h>
#include <openssl/ec.h>
#include <openssl/err.h>
#include <openssl/param_build.h>

#include <cassert>

#include "internal_log.h"

namespace xyzlog {
namespace crypto {

EcdhKey::EcdhKey() {
  // 创建密钥生成上下文
  auto pkey_ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new_from_name(nullptr, "EC", nullptr), &EVP_PKEY_CTX_free);
  if (!pkey_ctx) {
    ThrowOpensslError("EVP_PKEY_CTX_new_id failed");
  }
  // 初始化密钥生成模式
  if (EVP_PKEY_keygen_init(pkey_ctx.get()) <= 0) {
    ThrowOpensslError("EVP_PKEY_keygen_init failed");
  }

  // 设置椭圆曲线
  OSSL_PARAM params[] = {
      OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME, "P-256", 0),
      OSSL_PARAM_construct_end()};
  if (EVP_PKEY_CTX_set_params(pkey_ctx.get(), params) <= 0) {
    ThrowOpensslError("EVP_PKEY_CTX_set_params failed");
  }
  EVP_PKEY* raw_pkey = nullptr;
  if (EVP_PKEY_generate(pkey_ctx.get(), &raw_pkey) <= 0) {
    ThrowOpensslError("EVP_PKEY_generate failed");
  }
  pkey_.reset(raw_pkey);
}

EcdhKey::EcdhKey(const CryptoBuffer& private_key,
                 const CryptoBuffer& public_key) {
  if (private_key.size() != kPrivateKeySize) {
    ThrowOpensslError("Invalid private key length");
  }
  if (public_key.size() != kPublicKeySize) {
    ThrowOpensslError("Invalid public key length");
  }

  auto bn_priv = std::unique_ptr<BIGNUM, decltype(&BN_free)>(
      BN_bin2bn(private_key.data(), private_key.size(), nullptr), &BN_free);
  if (!bn_priv) {
    ThrowOpensslError("BN_bin2bn failed for private key");
  }

  auto param_bld = std::unique_ptr<OSSL_PARAM_BLD, decltype(&OSSL_PARAM_BLD_free)>(
      OSSL_PARAM_BLD_new(), &OSSL_PARAM_BLD_free);
  if (!param_bld ||
      !OSSL_PARAM_BLD_push_utf8_string(param_bld.get(), OSSL_PKEY_PARAM_GROUP_NAME, "P-256", 0) ||
      !OSSL_PARAM_BLD_push_BN(param_bld.get(), OSSL_PKEY_PARAM_PRIV_KEY, bn_priv.get()) ||
      !OSSL_PARAM_BLD_push_octet_string(param_bld.get(), OSSL_PKEY_PARAM_PUB_KEY,
                                        public_key.data(), public_key.size())) {
    ERR_print_errors_fp(stderr);
    ThrowOpensslError("OSSL_PARAM_BLD failed");
  }

  auto params = std::unique_ptr<OSSL_PARAM, decltype(&OSSL_PARAM_free)>(
      OSSL_PARAM_BLD_to_param(param_bld.get()), &OSSL_PARAM_free);
  if (!params) {
    ERR_print_errors_fp(stderr);
    ThrowOpensslError("OSSL_PARAM_BLD_to_param failed");
  }

  auto ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new_from_name(nullptr, "EC", nullptr), &EVP_PKEY_CTX_free);
  if (!ctx || EVP_PKEY_fromdata_init(ctx.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    ThrowOpensslError("EVP_PKEY_fromdata_init failed");
  }

  EVP_PKEY* raw_pkey = nullptr;
  if (EVP_PKEY_fromdata(ctx.get(), &raw_pkey, EVP_PKEY_KEYPAIR, params.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    ThrowOpensslError("EVP_PKEY_fromdata failed");
  }

  pkey_.reset(raw_pkey);
}


CryptoBuffer EcdhKey::ExportPrivateKey() const {
  if (!pkey_) {
    LOG_ERROR("Invalid EVP_PKEY, cannot export raw private key");
    return {};
  }
  BIGNUM* bn_priv = nullptr;
  if (EVP_PKEY_get_bn_param(pkey_.get(), OSSL_PKEY_PARAM_PRIV_KEY, &bn_priv) <=
      0) {
    ERR_print_errors_fp(stderr);
    return {};
  }
  auto bn_priv_ptr =
      std::unique_ptr<BIGNUM, decltype(&BN_free)>(bn_priv, &BN_free);

  CryptoBuffer result(kPrivateKeySize, 0);
  if (BN_bn2binpad(bn_priv_ptr.get(), result.data(), result.size()) < 0) {
    ERR_print_errors_fp(stderr);
    return {};
  }
  return result;
}

CryptoBuffer EcdhKey::ExportPublicKey() const {
  if (!pkey_) {
    LOG_ERROR("Invalid EVP_PKEY, cannot export public key");
    return {};
  }
  size_t pub_len = 0;
  if (!EVP_PKEY_get_octet_string_param(pkey_.get(), OSSL_PKEY_PARAM_PUB_KEY,
                                       nullptr, 0, &pub_len)) {
    ERR_print_errors_fp(stderr);
    return {};
  }
  CryptoBuffer result(pub_len);
  if (!EVP_PKEY_get_octet_string_param(pkey_.get(), OSSL_PKEY_PARAM_PUB_KEY,
                                       result.data(), pub_len, nullptr)) {
    ERR_print_errors_fp(stderr);
    return {};
  }
  return result;
}

CryptoBuffer EcdhKey::DeriveSharedSecret(const CryptoBuffer& peer_key) const {
  if (!pkey_ || peer_key.empty()) {
    LOG_ERROR("Invalid local or peer key");
    return {};
  }
  auto param_bld = std::unique_ptr<OSSL_PARAM_BLD, decltype(&OSSL_PARAM_BLD_free)>(
      OSSL_PARAM_BLD_new(), &OSSL_PARAM_BLD_free);
  if (!param_bld ||
      !OSSL_PARAM_BLD_push_utf8_string(param_bld.get(), OSSL_PKEY_PARAM_GROUP_NAME, "P-256", 0) ||
      !OSSL_PARAM_BLD_push_octet_string(param_bld.get(), OSSL_PKEY_PARAM_PUB_KEY,
                                        peer_key.data(), peer_key.size())) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("OSSL_PARAM_BLD failed for peer key");
    return {};
  }

  auto params = std::unique_ptr<OSSL_PARAM, decltype(&OSSL_PARAM_free)>(
      OSSL_PARAM_BLD_to_param(param_bld.get()), &OSSL_PARAM_free);
  if (!params) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("OSSL_PARAM_BLD_to_param failed");
    return {};
  }

  auto ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new_from_name(nullptr, "EC", nullptr), &EVP_PKEY_CTX_free);
  if (!ctx || EVP_PKEY_fromdata_init(ctx.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_fromdata_init failed");
    return {};
  }

  // 从公钥创建临时 EVP_PKEY
  EVP_PKEY* peer_pkey = nullptr;
  if (EVP_PKEY_fromdata(ctx.get(), &peer_pkey, EVP_PKEY_PUBLIC_KEY, params.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_fromdata failed for peer key");
    return {};
  }
  auto peer_pkey_guard = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>(
      peer_pkey, &EVP_PKEY_free);

  // 创建派生上下文
  auto derive_ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
      EVP_PKEY_CTX_new(pkey_.get(), nullptr), &EVP_PKEY_CTX_free);
  if (!derive_ctx || EVP_PKEY_derive_init(derive_ctx.get()) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_derive_init failed");
    return {};
  }

  // 设置对方公钥
  if (EVP_PKEY_derive_set_peer(derive_ctx.get(), peer_pkey) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_derive_set_peer failed");
    return {};
  }

  // 获取共享密钥长度
  size_t shared_len = 0;
  if (EVP_PKEY_derive(derive_ctx.get(), nullptr, &shared_len) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_derive failed (length query)");
    return {};
  }

  // 获取共享密钥
  CryptoBuffer shared(shared_len);
  if (EVP_PKEY_derive(derive_ctx.get(), shared.data(), &shared_len) <= 0) {
    ERR_print_errors_fp(stderr);
    LOG_ERROR("EVP_PKEY_derive failed");
    return {};
  }

  shared.resize(shared_len); 
  return shared;
}


}  // namespace crypto
}  // namespace xyzlog