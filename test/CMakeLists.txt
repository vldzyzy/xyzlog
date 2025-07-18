<<<<<<< HEAD
<<<<<<< HEAD
find_package(fmt CONFIG REQUIRED)

add_executable(test test.cc)
=======
# 开启 CTest 支持。这是使用 add_test() 的前提。
enable_testing()

=======
>>>>>>> feature/context
find_package(GTest CONFIG REQUIRED)
# ---------------------------------------------
# 测试模块: context
# ---------------------------------------------
<<<<<<< HEAD
>>>>>>> feature/space

add_executable(test_defer test_defer.cc)

target_link_libraries(test_defer PRIVATE
    project_options
    xyzlog::xyzlog
<<<<<<< HEAD
    fmt::fmt
)
=======
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME DeferTest COMMAND test_defer)

# ---------------------------------------------
# 测试模块: Space
# ---------------------------------------------

add_executable(test_space test_space.cc)

target_link_libraries(test_space PRIVATE
=======
add_executable(test_context test_context.cc)

target_link_libraries(test_context PRIVATE
>>>>>>> feature/context
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

<<<<<<< HEAD
add_test(NAME SpaceTest COMMAND test_space)
>>>>>>> feature/space
=======
add_test(NAME ContextTest COMMAND test_context)
>>>>>>> feature/context
