#include "space.h"
#include <gtest/gtest.h>

TEST(SpaceTest, Constructors) {
    // 默认构造
    xyzlog::bytes b1;
    EXPECT_EQ(b1.count(), 0);

    // 单参数构造
    xyzlog::kilobytes kb1(1024);
    EXPECT_EQ(kb1.count(), 1024);

    // 拷贝构造（可以跨类型）
    xyzlog::megabytes mb1(kb1);
    EXPECT_EQ(mb1.count(), 1);

    // 移动构造
    xyzlog::megabytes mb2(std::move(kb1));
    EXPECT_EQ(mb2.count(), 1);  
    EXPECT_EQ(kb1.count(), 1024);  
}

TEST(SpaceTest, Assignment) {
    // 拷贝赋值
    xyzlog::kilobytes kb1(1024);
    xyzlog::kilobytes kb2;
    kb2 = kb1;
    EXPECT_EQ(kb2.count(), 1024);

    // 移动赋值
    xyzlog::megabytes mb1(20);
    xyzlog::megabytes mb2;
    mb2 = std::move(mb1);
    EXPECT_EQ(mb2.count(), 20);
    EXPECT_EQ(mb1.count(), 20); 
}

TEST(SpaceTest, SpaceCast) {
    xyzlog::bytes b1(1024);
    auto kb1 = xyzlog::space_cast<xyzlog::kilobytes>(b1);
    EXPECT_EQ(kb1.count(), 1);

    xyzlog::gigabytes gb1(1);
    auto kb2 = xyzlog::space_cast<xyzlog::kilobytes>(gb1);
    EXPECT_EQ(kb2.count(), 1024 * 1024);
}

TEST(SpaceTest, Operators) {
    // +, -
    xyzlog::bytes b1(20), b2(10);
    auto b3 = b1 + b2;
    EXPECT_EQ(b3.count(), 30);

    auto b4 = b1 - b2;
    EXPECT_EQ(b4.count(), 10);

    // +=, -=, *=, /=, %=
    b1 += b2;
    EXPECT_EQ(b1.count(), 30);

    b1 -= b2;
    EXPECT_EQ(b1.count(), 20);

    b1 *= 5;
    EXPECT_EQ(b1.count(), 100);

    b1 /= 5;
    EXPECT_EQ(b1.count(), 20);

    b1 %= 3;
    EXPECT_EQ(b1.count(), 2);

    // ++, --
    EXPECT_EQ((++b1).count(), 3);
    EXPECT_EQ((b1++).count(), 3);
    EXPECT_EQ(b1.count(), 4);

    EXPECT_EQ((--b1).count(), 3);
    EXPECT_EQ((b1--).count(), 3);
    EXPECT_EQ(b1.count(), 2);

    // 正负号
    EXPECT_EQ(+b1.count(), 2);
    EXPECT_EQ(-b1.count(), -2);
}