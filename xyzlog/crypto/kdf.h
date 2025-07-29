#pragma once
#include <optional>

#include "crypto_common.h"

namespace xyzlog {
namespace crypto {

// 使用HKDF，从输入密钥材料派生出新密钥
std::optional<CryptoBuffer> Hkdf(const CryptoBuffer& ikm,
                                 const CryptoBuffer& salt,
                                 const CryptoBuffer& info, size_t output_len,
                                 const char* digest_name = "SHA-256");

}  // namespace crypto
}  // namespace xyzlog