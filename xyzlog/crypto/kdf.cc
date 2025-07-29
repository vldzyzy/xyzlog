#include "kdf.h"

#include <openssl/core_names.h>
#include <openssl/err.h>
#include <openssl/kdf.h>
#include <openssl/evp.h>


namespace xyzlog {
namespace crypto {

std::optional<CryptoBuffer> Hkdf(const CryptoBuffer& ikm,
                                 const CryptoBuffer& salt,
                                 const CryptoBuffer& info, size_t output_len,
                                 const char* digest_name) {
  auto kdf = std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)>(
      EVP_KDF_fetch(nullptr, "HKDF", nullptr), &EVP_KDF_free);
  if (!kdf) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  auto kdf_ctx = std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)>(
      EVP_KDF_CTX_new(kdf.get()), &EVP_KDF_CTX_free);
  if (!kdf_ctx) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }

  OSSL_PARAM params[] = {
      OSSL_PARAM_construct_utf8_string(OSSL_KDF_PARAM_DIGEST,
                                       const_cast<char*>(digest_name), 0),
      OSSL_PARAM_construct_octet_string(
          OSSL_KDF_PARAM_KEY,
          const_cast<void*>(static_cast<const void*>(ikm.data())), ikm.size()),
      OSSL_PARAM_construct_octet_string(
          OSSL_KDF_PARAM_SALT,
          const_cast<void*>(static_cast<const void*>(salt.data())),
          salt.size()),
      OSSL_PARAM_construct_octet_string(
          OSSL_KDF_PARAM_INFO,
          const_cast<void*>(static_cast<const void*>(info.data())),
          info.size()),
      OSSL_PARAM_construct_end()};

  CryptoBuffer derived_key(output_len);
  if (EVP_KDF_derive(kdf_ctx.get(), derived_key.data(), derived_key.size(),
                     params) <= 0) {
    ERR_print_errors_fp(stderr);
    return std::nullopt;
  }
  return derived_key;
}

}  // namespace crypto
}  // namespace xyzlog