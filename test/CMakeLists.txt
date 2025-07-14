find_package(GTest CONFIG REQUIRED)
# ---------------------------------------------
# 测试模块: context
# ---------------------------------------------
add_executable(test_context test_context.cc)

target_link_libraries(test_context PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME ContextTest COMMAND test_context)