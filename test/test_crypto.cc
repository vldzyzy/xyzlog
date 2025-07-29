#include <gtest/gtest.h>

#include <stdexcept>

#include "crypto/aes_crypter.h"
#include "crypto/crypto_common.h"
#include "crypto/ecdh_key.h"
#include "crypto/kdf.h"


// 使用您定义的命名空间
using namespace xyzlog::crypto;

// 使用测试套件(Test Fixture)来组织相关的测试
class CryptoPipelineTest : public ::testing::Test {
 protected:
  // 为多个测试用例准备一些通用的数据
  CryptoBuffer plaintext_{'H', 'e', 'l', 'l', 'o', ',', ' ',
                          'W', 'o', 'r', 'l', 'd', '!'};
  CryptoBuffer associated_data_{'S', 'e', 's', 's', 'i', 'o', 'n',
                                'I', 'D', ':', ' ', '1', '2', '3'};
};

// 测试1: 完整的 "ECDH -> HKDF -> AES-GCM" 成功流程
TEST_F(CryptoPipelineTest, FullWorkflowShouldSucceed) {
  // === 1. 密钥生成阶段 ===
  // Alice 和 Bob 各自生成自己的密钥对。
  // 由于构造函数可能抛出异常，我们使用 ASSERT_NO_THROW 来验证成功创建。
  std::unique_ptr<EcdhKey> alice_key;
  std::unique_ptr<EcdhKey> bob_key;
  ASSERT_NO_THROW({ alice_key = std::make_unique<EcdhKey>("P-256"); })
      << "Alice failed to generate key with a valid curve name.";
  ASSERT_NO_THROW({ bob_key = std::make_unique<EcdhKey>("P-256"); })
      << "Bob failed to generate key with a valid curve name.";

  // === 2. 公钥交换阶段 ===
  // Alice 和 Bob 导出并交换公钥
  auto alice_pub_key = alice_key->ExportPulicKey();
  auto bob_pub_key = bob_key->ExportPulicKey();
  ASSERT_FALSE(alice_pub_key.empty());
  ASSERT_FALSE(bob_pub_key.empty());

  // === 3. 共享密钥派生阶段 (ECDH) ===
  // 双方各自计算共享密钥
  auto shared_secret_alice_opt = alice_key->DeriveSharedSecret(bob_pub_key);
  auto shared_secret_bob_opt = bob_key->DeriveSharedSecret(alice_pub_key);
  ASSERT_TRUE(shared_secret_alice_opt.has_value());
  ASSERT_TRUE(shared_secret_bob_opt.has_value());

  // **核心断言**: 双方计算出的共享密钥必须完全相同
  ASSERT_EQ(*shared_secret_alice_opt, *shared_secret_bob_opt);

  // === 4. 对称密钥派生阶段 (HKDF) ===
  const CryptoBuffer& shared_secret = *shared_secret_alice_opt;
  CryptoBuffer salt = {0x11, 0x22, 0x33};
  CryptoBuffer info = {'x', 'y', 'z', 'l', 'o', 'g'};

  auto symmetric_key_opt =
      Hkdf(shared_secret, salt, info, AesGcmCrypter::KEY_SIZE);
  ASSERT_TRUE(symmetric_key_opt.has_value());
  const CryptoBuffer& symmetric_key = *symmetric_key_opt;
  ASSERT_EQ(symmetric_key.size(), AesGcmCrypter::KEY_SIZE);

  // === 5. 加密/解密阶段 (AES-128-GCM) ===
  AesGcmCrypter crypter(symmetric_key);
  auto ciphertext_opt = crypter.Encrypt(plaintext_, associated_data_);
  ASSERT_TRUE(ciphertext_opt.has_value());

  auto decrypted_opt = crypter.Decrypt(*ciphertext_opt, associated_data_);
  ASSERT_TRUE(decrypted_opt.has_value());

  // **核心断言**: 解密后的明文必须与原始明文完全相同
  ASSERT_EQ(*decrypted_opt, plaintext_);
}

// 测试2: 关键的失败和边界情况
TEST_F(CryptoPipelineTest, ShouldHandleFailuresGracefully) {
  // === EcdhKey 构造失败测试 ===
  // 尝试使用一个无效的曲线名称，期望它抛出 std::runtime_error
  ASSERT_THROW(EcdhKey key("Invalid-Curve-Name-123"), std::runtime_error);

  // === AesGcmCrypter 构造失败测试 ===
  // 尝试使用一个错误长度的密钥，期望它抛出 std::invalid_argument
  CryptoBuffer short_key(AesGcmCrypter::KEY_SIZE - 1, 0);
  CryptoBuffer long_key(AesGcmCrypter::KEY_SIZE + 1, 0);
  ASSERT_THROW(AesGcmCrypter crypter(short_key), std::invalid_argument);
  ASSERT_THROW(AesGcmCrypter crypter(long_key), std::invalid_argument);

  // === 认证失败测试 (数据篡改) ===
  // 准备一个有效的加密器和密文
  EcdhKey alice_key;
  auto shared_secret = alice_key.DeriveSharedSecret(alice_key.ExportPulicKey());
  auto symmetric_key = Hkdf(*shared_secret, {}, {}, AesGcmCrypter::KEY_SIZE);
  AesGcmCrypter crypter(*symmetric_key);
  auto ciphertext_opt = crypter.Encrypt(plaintext_, associated_data_);
  ASSERT_TRUE(ciphertext_opt.has_value());
  auto ciphertext = *ciphertext_opt;

  // 1. 篡改密文
  CryptoBuffer tampered_ciphertext = ciphertext;
  tampered_ciphertext[tampered_ciphertext.size() / 2]++;  // 改变其中一个字节
  auto tampered_result1 =
      crypter.Decrypt(tampered_ciphertext, associated_data_);
  // **核心断言**: 解密必须失败 (返回 std::nullopt)
  ASSERT_FALSE(tampered_result1.has_value())
      << "Decryption MUST fail for tampered ciphertext.";

  // 2. 使用错误的关联数据
  CryptoBuffer wrong_aad = associated_data_;
  wrong_aad[0]++;
  auto tampered_result2 = crypter.Decrypt(ciphertext, wrong_aad);
  // **核心断言**: 解密必须失败
  ASSERT_FALSE(tampered_result2.has_value())
      << "Decryption MUST fail for wrong AAD.";
}
