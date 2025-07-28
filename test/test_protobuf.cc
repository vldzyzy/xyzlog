#include <gtest/gtest.h>
#include <string>
#include <vector>

#include "effective_msg.pb.h"

// 测试套件，专门用于测试EffectiveMsg
class EffectiveMsgTest : public ::testing::Test {
protected:
    // 在这里可以设置一些所有测试用例都可能用到的通用数据
    void SetUp() override {
        // 填充原始消息对象
        original_msg_.set_level(1); // e.g., 1 for INFO
        original_msg_.set_timestamp(1678886400123LL);
        original_msg_.set_pid(1024);
        original_msg_.set_tid(2048);
        original_msg_.set_line(42);
        original_msg_.set_file_name("main.cc");
        original_msg_.set_func_name("ProcessRequest");
        original_msg_.set_log_info("User authentication successful.");
    }

    // 声明一个原始消息对象，供测试使用
    EffectiveMsg original_msg_;
};

// 测试核心功能：序列化和反序列化的往返一致性
TEST_F(EffectiveMsgTest, SerializationRoundTrip) {
    // 1. 序列化
    std::string serialized_data;
    ASSERT_TRUE(original_msg_.SerializeToString(&serialized_data))
        << "Failed to serialize the original message.";
    
    // 确保序列化后产生了数据
    ASSERT_FALSE(serialized_data.empty());

    // 2. 反序列化
    EffectiveMsg parsed_msg;
    ASSERT_TRUE(parsed_msg.ParseFromString(serialized_data))
        << "Failed to parse from the serialized data.";

    // 3. 断言：验证每个字段都与原始值完全相同
    ASSERT_EQ(original_msg_.level(), parsed_msg.level());
    ASSERT_EQ(original_msg_.timestamp(), parsed_msg.timestamp());
    ASSERT_EQ(original_msg_.pid(), parsed_msg.pid());
    ASSERT_EQ(original_msg_.tid(), parsed_msg.tid());
    ASSERT_EQ(original_msg_.line(), parsed_msg.line());
    ASSERT_EQ(original_msg_.file_name(), parsed_msg.file_name());
    ASSERT_EQ(original_msg_.func_name(), parsed_msg.func_name());
    ASSERT_EQ(original_msg_.log_info(), parsed_msg.log_info());
}

// 测试默认值（对于proto3）
TEST_F(EffectiveMsgTest, DefaultValues) {
    EffectiveMsg default_msg;

    // 在proto3中，未设置的字段会返回其类型的默认值
    ASSERT_EQ(default_msg.level(), 0);
    ASSERT_EQ(default_msg.timestamp(), 0);
    ASSERT_EQ(default_msg.pid(), 0);
    ASSERT_EQ(default_msg.tid(), 0);
    ASSERT_EQ(default_msg.line(), 0);
    ASSERT_TRUE(default_msg.file_name().empty());
    ASSERT_TRUE(default_msg.func_name().empty());
    ASSERT_TRUE(default_msg.log_info().empty());
}
