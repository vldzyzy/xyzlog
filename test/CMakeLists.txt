# 开启 CTest 支持。这是使用 add_test() 的前提。
enable_testing()

find_package(GTest CONFIG REQUIRED)
# ---------------------------------------------
# 测试模块: defer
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

# ---------------------------------------------
# 测试模块: compress
# ---------------------------------------------

add_executable(test_compress test_compress.cc)

target_link_libraries(test_compress PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME CompressTest COMMAND test_compress)

# ---------------------------------------------
# 测试模块: crypto
# ---------------------------------------------

add_executable(test_crypto test_crypto.cc)

target_link_libraries(test_crypto PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

add_test(NAME CryptoTest COMMAND test_crypto)

# ---------------------------------------------
# 测试模块: protobuf
# ---------------------------------------------

add_executable(test_protobuf test_protobuf.cc)

target_link_libraries(test_protobuf PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)

target_include_directories(test_protobuf PRIVATE
    ${CMAKE_BINARY_DIR}/xyzlog/protobuf
)

add_test(NAME ProtobufTest COMMAND test_protobuf)