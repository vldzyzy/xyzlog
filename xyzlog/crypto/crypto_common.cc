#include "crypto_common.h"

#include <openssl/err.h>

#include <iomanip>
#include <sstream>
#include <stdexcept>


namespace xyzlog {
namespace crypto {

std::string BinToHex(const std::vector<unsigned char>& data) {
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (const auto& byte : data) {
    ss << std::setw(2) << static_cast<int>(byte);
  }
  return ss.str();
}

std::vector<unsigned char> HexToBin(const std::string& hex_str) {
  CryptoBuffer binary_data;
  binary_data.reserve(hex_str.length() / 2);
  for (size_t i = 0; i < hex_str.length(); i += 2) {
    std::string byte_string = hex_str.substr(i, 2);
    unsigned long byte_value = std::stoul(byte_string, nullptr, 16);
    binary_data.push_back(static_cast<Byte>(byte_value));
  }
  return binary_data;
}

void ThrowOpensslError(const std::string& msg) {
  std::ostringstream oss;
  oss << msg << ": ";
  unsigned long err = ERR_get_error();
  if (err != 0) {
    char buf[256];
    ERR_error_string_n(err, buf, sizeof(buf));
    oss << buf;
  } else {
    oss << "Unknown OpenSSL error";
  }
  ERR_print_errors_fp(stderr);
  throw std::runtime_error(oss.str());
}

}  // namespace crypto
}  // namespace xyzlog