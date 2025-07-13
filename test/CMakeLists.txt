=======
# 开启 CTest 支持。这是使用 add_test() 的前提。
enable_testing()

find_package(GTest CONFIG REQUIRED)

# ---------------------------------------------
# 测试模块: Defer
# ---------------------------------------------

add_executable(test_context test_context.cc)

target_link_libraries(test_context PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME ContextTest COMMAND test_context)

# ---------------------------------------------
# 测试模块: Defer
# ---------------------------------------------

add_executable(test_defer test_defer.cc)

target_link_libraries(test_defer PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME DeferTest COMMAND test_defer)

# ---------------------------------------------
# 测试模块: Space
# ---------------------------------------------

add_executable(test_space test_space.cc)

target_link_libraries(test_space PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME SpaceTest COMMAND test_space)
