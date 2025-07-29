if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_linux.cc)
    set(UTIL_SRCS utils/sys_util_linux.cc utils/sys_util.cc utils/file_util.cc)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_win.cc)
    set(UTIL_SRCS utils/sys_util_win.cc utils/sys_util.cc utils/file_util.cc)
else()
    message(FATAL_ERROR "Unsupported OS.")
endif()

set(SINK_SRCS sinks/console_sink.cc)
set(FORMATTER_SRCS formatter/default_formatter.cc formatter/effective_formatter.cc)
set(CONTEXT_SRCS context/thread_pool.cc context/executor.cc context/context.cc)
set(COMPRESS_SRCS compress/zlib_compress.cc compress/zstd_compress.cc)
set(CRYPTO_SRCS crypto/crypto_common.cc crypto/ecdh_key.cc crypto/kdf.cc crypto/aes_crypter.cc)

set(SRCS
    log_handle.cc
    ${FORMATTER_SRCS}
    ${MMAP_SRCS}
    ${UTIL_SRCS}
    ${SINK_SRCS}
    ${CONTEXT_SRCS}
    ${COMPRESS_SRCS}
    ${CRYPTO_SRCS}
)

find_package(ZLIB REQUIRED)
find_package(zstd CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(protobuf CONFIG REQUIRED)

add_library(xyzlog STATIC ${SRCS})
add_library(xyzlog::xyzlog ALIAS xyzlog)

protobuf_generate(
    TARGET xyzlog
    PROTOS proto/effective_msg.proto
)

target_include_directories(xyzlog PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(xyzlog PRIVATE
    project_options
    ZLIB::ZLIB
    zstd::libzstd
    OpenSSL::Crypto
    protobuf::libprotobuf
)
