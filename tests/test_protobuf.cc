#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "formatter/effective_formatter.h"
#include "utils/sys_util.h"

#include "effective_msg.pb.h"

using namespace xyzlog;

class EffectiveFormatterTest : public ::testing::Test {
protected:
    EffectiveFormatter formatter_;
    LogMsg log_msg_{
        {"/src/main.cc", 42, "this_function"},
        LogLevel::kInfo,
        "User authentication successful.",
    };
};

// 测试核心功能：格式化与序列化
TEST_F(EffectiveFormatterTest, CorrectlyFormatsAndSerializesLogMsg) {
    // 1. 准备输入和输出
    MemoryBuf output_buffer;

    // 记录调用前的时间戳，用于后续验证
    auto time_before = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // 2. 执行被测试的Format方法
    formatter_.Format(log_msg_, &output_buffer);

    // 记录调用后的时间戳
    auto time_after = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // 3. 验证输出
    ASSERT_FALSE(output_buffer.empty()) << "Formatter produced an empty output.";

    // 4. 反序列化输出，以检查其内容
    EffectiveMsg parsed_msg;
    ASSERT_TRUE(parsed_msg.ParseFromString(output_buffer))
        << "Failed to parse the serialized output buffer.";

    // 5. 断言：验证每个字段是否被正确填充
    // 验证直接映射的字段
    EXPECT_EQ(parsed_msg.level(), static_cast<int32_t>(log_msg_.level));
    EXPECT_EQ(parsed_msg.line(), log_msg_.location.line);
    EXPECT_EQ(parsed_msg.file_name(), log_msg_.location.file_name);
    EXPECT_EQ(parsed_msg.func_name(), log_msg_.location.func_name);
    EXPECT_EQ(parsed_msg.log_info(), log_msg_.message);

    // 验证通过系统调用获取的字段
    EXPECT_EQ(parsed_msg.pid(), GetProcessId());
    EXPECT_EQ(parsed_msg.tid(), GetThreadId());

    // 验证时间戳。由于时间在流动，我们只验证它在一个合理的范围内。
    EXPECT_GE(parsed_msg.timestamp(), time_before);
    EXPECT_LE(parsed_msg.timestamp(), time_after);
}