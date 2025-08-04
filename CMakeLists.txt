cmake_minimum_required(VERSION 3.20)
project(xyzlog VERSION 1.0.0.0 LANGUAGES CXX C)

add_library(project_options INTERFACE)
target_compile_features(project_options INTERFACE cxx_std_17 c_std_11)

option(ENABLE_LOGGING "Enable logging" ON)
if(ENABLE_LOGGING)
    target_compile_definitions(project_options INTERFACE ENABLE_LOGGING)
endif()

if(MSVC)
    target_compile_options(project_options INTERFACE
        /MP
        $<$<CONFIG:Release>:/Zi>
        /utf-8
    )
    target_link_libraries(project_options INTERFACE Kernel32)
else()
    target_compile_options(project_options INTERFACE -fPIC)
    find_package(Threads REQUIRED)
    target_link_libraries(project_options INTERFACE Threads::Threads)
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

target_link_libraries(proto PUBLIC 
    protobuf::libprotobuf
)


add_subdirectory(xyzlog)
add_subdirectory(test)
add_subdirectory(ceshi)
add_subdirectory(decode)