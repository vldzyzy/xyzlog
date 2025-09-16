# 开启 CTest 支持。这是使用 add_test() 的前提。
enable_testing()

find_package(GTest CONFIG REQUIRED)

# ---------------------------------------------
# 测试模块: mmap
# ---------------------------------------------

# add_executable(test_mmap test_mmap.cc)

# target_link_libraries(test_mmap PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_mmap PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME mmapTest COMMAND test_mmap)

# ---------------------------------------------
# 测试模块: defer
# ---------------------------------------------

# add_executable(test_defer test_defer.cc)

# target_link_libraries(test_defer PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_defer PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME DeferTest COMMAND test_defer)

# ---------------------------------------------
# 测试模块: Space
# ---------------------------------------------

# add_executable(test_space test_space.cc)

# target_link_libraries(test_space PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_space PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME SpaceTest COMMAND test_space)

# ---------------------------------------------
# 测试模块: context
# ---------------------------------------------

# add_executable(test_context test_context.cc)

# target_link_libraries(test_context PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_context PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME ContextTest COMMAND test_context)

# ---------------------------------------------
# 测试模块: compress
# ---------------------------------------------

# add_executable(test_compress test_compress.cc)

# target_link_libraries(test_compress PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_compress PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )


# add_test(NAME CompressTest COMMAND test_compress)

# ---------------------------------------------
# 测试模块: crypto
# ---------------------------------------------

# add_executable(test_crypto test_crypto.cc)

# target_link_libraries(test_crypto PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
# )

# target_include_directories(test_crypto PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME CryptoTest COMMAND test_crypto)

# ---------------------------------------------
# 测试模块: protobuf
# ---------------------------------------------

add_executable(test_protobuf test_protobuf.cc)

target_link_libraries(test_protobuf PRIVATE
    xyzlog_private_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
    xyzlog::proto
)

target_include_directories(test_protobuf PRIVATE
    ${PROJECT_SOURCE_DIR}/xyzlog
)

add_test(NAME ProtobufTest COMMAND test_protobuf)

# # ---------------------------------------------
# # 测试模块: effective_sink decode
# # ---------------------------------------------

# set(DECODE_SRC ${PROJECT_SOURCE_DIR}/decode/decode.cc ${PROJECT_SOURCE_DIR}/decode/decode_formatter.cc)
# add_executable(test_effectivesink_decode test_effectivesink_decode.cc ${DECODE_SRC})

# target_link_libraries(test_effectivesink_decode PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     GTest::gtest
#     GTest::gtest_main
#     xyzlog::proto
# )

# target_include_directories(test_effectivesink_decode PRIVATE
#     ${PROJECT_SOURCE_DIR}/xyzlog
# )

# add_test(NAME effectivesink_decodeTest COMMAND test_effectivesink_decode)