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
  ASSERT_NO_THROW({ alice_key = std::make_unique<EcdhKey>(); })
      << "Alice failed to generate key.";
  ASSERT_NO_THROW({ bob_key = std::make_unique<EcdhKey>(); })
      << "Bob failed to generate key.";

  // === 2. 公钥交换阶段 ===
  // Alice 和 Bob 导出并交换公钥
  auto alice_pub_key = alice_key->ExportPublicKey();
  auto bob_pub_key = bob_key->ExportPublicKey();
  ASSERT_FALSE(alice_pub_key.empty());
  ASSERT_FALSE(bob_pub_key.empty());

  // === 3. 共享密钥派生阶段 (ECDH) ===
  // 双方各自计算共享密钥
  auto shared_secret_alice = alice_key->DeriveSharedSecret(bob_pub_key);
  auto shared_secret_bob = bob_key->DeriveSharedSecret(alice_pub_key);
  ASSERT_FALSE(shared_secret_alice.empty());
  ASSERT_FALSE(shared_secret_bob.empty());

  // **核心断言**: 双方计算出的共享密钥必须完全相同
  ASSERT_EQ(shared_secret_alice, shared_secret_bob);

  // === 4. 对称密钥派生阶段 (HKDF) ===
  const CryptoBuffer& shared_secret = shared_secret_alice;
  CryptoBuffer salt = {0x11, 0x22, 0x33};
  CryptoBuffer info = {'x', 'y', 'z', 'l', 'o', 'g'};

  auto symmetric_key =
      Hkdf(shared_secret, salt, info, AesGcmCrypter::KEY_SIZE);
  ASSERT_FALSE(symmetric_key.empty());
  ASSERT_EQ(symmetric_key.size(), AesGcmCrypter::KEY_SIZE);

  // === 5. 加密/解密阶段 (AES-128-GCM) ===
  AesGcmCrypter crypter(symmetric_key);
  auto ciphertext = crypter.Encrypt(plaintext_, associated_data_);
  ASSERT_FALSE(ciphertext.empty());

  auto decrypted = crypter.Decrypt(ciphertext, associated_data_);
  ASSERT_FALSE(decrypted.empty());

  // **核心断言**: 解密后的明文必须与原始明文完全相同
  ASSERT_EQ(decrypted, plaintext_);
}

// 测试2: 关键的失败和边界情况
TEST_F(CryptoPipelineTest, ShouldHandleFailuresGracefully) {
  // === AesGcmCrypter 构造失败测试 ===
  // 尝试使用一个错误长度的密钥，期望它抛出 std::invalid_argument
  CryptoBuffer short_key(AesGcmCrypter::KEY_SIZE - 1, 0);
  CryptoBuffer long_key(AesGcmCrypter::KEY_SIZE + 1, 0);
  ASSERT_THROW(AesGcmCrypter crypter(short_key), std::invalid_argument);
  ASSERT_THROW(AesGcmCrypter crypter(long_key), std::invalid_argument);

  // === 认证失败测试 (数据篡改) ===
  // 准备一个有效的加密器和密文
  EcdhKey alice_key;
  auto shared_secret = alice_key.DeriveSharedSecret(alice_key.ExportPublicKey());
  auto symmetric_key = Hkdf(shared_secret, {}, {}, AesGcmCrypter::KEY_SIZE);
  AesGcmCrypter crypter(symmetric_key);
  auto ciphertext = crypter.Encrypt(plaintext_, associated_data_);
  ASSERT_FALSE(ciphertext.empty());

  // 1. 篡改密文
  CryptoBuffer tampered_ciphertext = ciphertext;
  tampered_ciphertext[tampered_ciphertext.size() / 2]++;
  auto tampered_result1 =
      crypter.Decrypt(tampered_ciphertext, associated_data_);
  // **核心断言**: 解密必须失败 (返回空缓冲区)
  ASSERT_TRUE(tampered_result1.empty())
      << "Decryption MUST fail for tampered ciphertext.";

  // 2. 使用错误的关联数据
  CryptoBuffer wrong_aad = associated_data_;
  wrong_aad[0]++;
  auto tampered_result2 = crypter.Decrypt(ciphertext, wrong_aad);
  // **核心断言**: 解密必须失败
  ASSERT_TRUE(tampered_result2.empty())
      << "Decryption MUST fail for wrong AAD.";
}

// 测试3: EcdhKey 密钥导入/导出功能测试
TEST_F(CryptoPipelineTest, EcdhKeyImportExportShouldWork) {
  // 1. 生成新密钥对
  EcdhKey original_key;

  // 2. 导出公钥和私钥
  auto pub_key = original_key.ExportPublicKey();
  auto priv_key = original_key.ExportPrivateKey();
  ASSERT_FALSE(pub_key.empty());
  ASSERT_FALSE(priv_key.empty());

  // 3. 使用导出的密钥创建新对象
  EcdhKey imported_key(priv_key, pub_key);

  // 4. 验证新对象导出的密钥与原对象相同
  auto imported_pub_key = imported_key.ExportPublicKey();
  auto imported_priv_key = imported_key.ExportPrivateKey();
  ASSERT_EQ(pub_key, imported_pub_key);
  ASSERT_EQ(priv_key, imported_priv_key);

  // 5. 验证两个密钥对象可以生成相同的共享密钥
  auto shared_secret1 = original_key.DeriveSharedSecret(imported_pub_key);
  auto shared_secret2 = imported_key.DeriveSharedSecret(pub_key);
  ASSERT_FALSE(shared_secret1.empty());
  ASSERT_FALSE(shared_secret2.empty());
  ASSERT_EQ(shared_secret1, shared_secret2);
}

// 测试4: HKDF 不同参数组合测试
TEST_F(CryptoPipelineTest, HkdfShouldHandleDifferentParameters) {
  // 准备基础材料
  CryptoBuffer input_key_material = {'t', 'e', 's', 't', ' ', 'd', 'a', 't', 'a'};
  CryptoBuffer salt = {0x11, 0x22, 0x33, 0x44};
  CryptoBuffer info = {'a', 'p', 'p', 'l', 'i', 'c', 'a', 't', 'i', 'o', 'n'};
  const size_t key_size = 16;  // 128位密钥

  // 1. 完整参数测试
  auto key1 = Hkdf(input_key_material, salt, info, key_size);
  ASSERT_FALSE(key1.empty());
  ASSERT_EQ(key1.size(), key_size);

  // 2. 无salt测试
  auto key2 = Hkdf(input_key_material, {}, info, key_size);
  ASSERT_FALSE(key2.empty());
  ASSERT_EQ(key2.size(), key_size);

  // 3. 无info测试
  auto key3 = Hkdf(input_key_material, salt, {}, key_size);
  ASSERT_FALSE(key3.empty());
  ASSERT_EQ(key3.size(), key_size);

  // 4. 无salt无info测试
  auto key4 = Hkdf(input_key_material, {}, {}, key_size);
  ASSERT_FALSE(key4.empty());
  ASSERT_EQ(key4.size(), key_size);

  // 5. 不同输入应产生不同输出
  ASSERT_NE(key1, key2);
  ASSERT_NE(key1, key3);
  ASSERT_NE(key1, key4);

  // 6. 相同输入应产生相同输出
  auto key1_again = Hkdf(input_key_material, salt, info, key_size);
  ASSERT_FALSE(key1_again.empty());
  ASSERT_EQ(key1, key1_again);

  // 7. 测试无效参数
  ASSERT_TRUE(Hkdf(input_key_material, salt, info, 0).empty());
  ASSERT_TRUE(Hkdf({}, salt, info, key_size).empty());
}

// 测试5: AesGcmCrypter 边界情况测试
TEST_F(CryptoPipelineTest, AesGcmCrypterShouldHandleEdgeCases) {
  // 准备密钥
  EcdhKey key;
  auto shared_secret = key.DeriveSharedSecret(key.ExportPublicKey());
  auto symmetric_key = Hkdf(shared_secret, {}, {}, AesGcmCrypter::KEY_SIZE);
  AesGcmCrypter crypter(symmetric_key);

  // 1. 空明文测试
  CryptoBuffer empty_plaintext;
  auto empty_ciphertext = crypter.Encrypt(empty_plaintext, associated_data_);
  ASSERT_FALSE(empty_ciphertext.empty());

  auto decrypted_empty = crypter.Decrypt(empty_ciphertext, associated_data_);
  ASSERT_TRUE(decrypted_empty.empty());

  // 2. 空关联数据测试
  CryptoBuffer empty_aad;
  auto ciphertext_with_empty_aad = crypter.Encrypt(plaintext_, empty_aad);
  ASSERT_FALSE(ciphertext_with_empty_aad.empty());

  auto decrypted_with_empty_aad = crypter.Decrypt(ciphertext_with_empty_aad, empty_aad);
  ASSERT_FALSE(decrypted_with_empty_aad.empty());
  ASSERT_EQ(decrypted_with_empty_aad, plaintext_);

  // 3. 大尺寸数据测试
  CryptoBuffer large_plaintext(1024 * 1024, 'A');  // 1MB数据
  auto large_ciphertext = crypter.Encrypt(large_plaintext, associated_data_);
  ASSERT_FALSE(large_ciphertext.empty());

  auto decrypted_large = crypter.Decrypt(large_ciphertext, associated_data_);
  ASSERT_FALSE(decrypted_large.empty());
  ASSERT_EQ(decrypted_large, large_plaintext);

  // 4. 重复使用同一加密器测试
  for (int i = 0; i < 5; ++i) {
    auto ciphertext = crypter.Encrypt(plaintext_, associated_data_);
    ASSERT_FALSE(ciphertext.empty());
    auto decrypted = crypter.Decrypt(ciphertext, associated_data_);
    ASSERT_FALSE(decrypted.empty());
    ASSERT_EQ(decrypted, plaintext_);
  }
}
