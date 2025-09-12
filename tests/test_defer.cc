#include "defer.h"
#include <gtest/gtest.h>

TEST(DeferTest, basic) {
    bool flag = false;
    {
        DEFER {
            flag = true;
        };
        EXPECT_EQ(flag, false);
    }
    EXPECT_EQ(flag, true);
}

TEST(DeferTest, ExceptionSafety) {
    bool flag = false;
    try {
        DEFER {
            flag = true;
        };
        throw std::runtime_error("DeferTest ExceptionSafety");
    } catch (const std::runtime_error& e) {
        std::cout << e.what() << std::endl;
    }
    EXPECT_TRUE(flag);
}