#pragma once

#include <openssl/ec.h>
#include <openssl/evp.h>

#include <memory>
#include <string>
#include <vector>


namespace xyzlog {
namespace crypto {

using Byte = unsigned char;

using CryptoBuffer = std::vector<Byte>;

std::string BinToHex(const std::vector<unsigned char>& data);

std::vector<unsigned char> HexToBin(const std::string& hex_str);

void ThrowOpensslError(const std::string& msg);

}  // namespace crypto
}  // namespace xyzlog