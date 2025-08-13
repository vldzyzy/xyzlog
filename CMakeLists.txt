cmake_minimum_required(VERSION 3.20)
project(xyzlog VERSION 1.0.0.0 LANGUAGES CXX C)

# 1. 创建公共接口库
add_library(xyzlog_interface INTERFACE)
target_compile_features(xyzlog_interface INTERFACE cxx_std_17 c_std_11)
if(MSVC)
    target_compile_options(xyzlog_interface INTERFACE /utf-8)
endif()

# 公共的功能开关
option(ENABLE_LOGGING "Enable logging" ON)
if(ENABLE_LOGGING)
    target_compile_definitions(xyzlog_interface INTERFACE ENABLE_LOGGING)
endif()

# 公共依赖库
find_package(fmt CONFIG REQUIRED)
target_link_libraries(xyzlog_interface INTERFACE fmt::fmt)

# 2. 创建私有实现选项库
add_library(xyzlog_private_options INTERFACE)

# 私有的编译性能和平台相关选项
if(MSVC)
    target_compile_options(xyzlog_private_options INTERFACE /MP $<$<CONFIG:Release>:/Zi>)
    target_link_libraries(xyzlog_private_options INTERFACE Kernel32)
else()
    target_compile_options(xyzlog_private_options INTERFACE -fPIC)
    find_package(Threads REQUIRED)
    target_link_libraries(xyzlog_private_options INTERFACE Threads::Threads)
endif()

# 私有的代码分析工具选项
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
if(ENABLE_ASAN)
    if(MSVC)
        target_compile_options(xyzlog_private_options INTERFACE /fsanitize=address)
    else()
        target_compile_options(xyzlog_private_options INTERFACE -fsanitize=address)
        target_link_options(xyzlog_private_options INTERFACE -fsanitize=address)
    endif()
endif()

find_package(protobuf CONFIG REQUIRED)
add_library(proto STATIC "") 
add_library(xyzlog::proto ALIAS proto)

protobuf_generate(
    TARGET proto
    PROTOC_OUT_DIR "${PROJECT_BINARY_DIR}/generated_protobuf"
    IMPORT_DIRS "${PROJECT_SOURCE_DIR}/xyzlog/protobuf"
    PROTOS "${PROJECT_SOURCE_DIR}/xyzlog/protobuf/effective_msg.proto"
)

target_include_directories(proto PUBLIC 
    $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated_protobuf>
)

target_link_libraries(proto
    PRIVATE
        xyzlog_private_options
    PUBLIC
        protobuf::libprotobuf
)


add_subdirectory(xyzlog)
add_subdirectory(test)
add_subdirectory(ceshi)
add_subdirectory(decode)