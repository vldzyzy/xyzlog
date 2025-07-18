cmake_minimum_required(VERSION 3.20)

project(xyzlog VERSION 1.0.0.0 LANGUAGES CXX C)

add_library(project_options INTERFACE)

target_include_directories(project_options INTERFACE
    ${PROJECT_SOURCE_DIR}/xyzlog
)

option(ENABLE_LOGGING "Enable logging" ON)  # 默认开启日志

target_compile_features(project_options INTERFACE cxx_std_17 c_std_11)

if(ENABLE_LOGGING)
    target_compile_definitions(project_options INTERFACE ENABLE_LOGGING)
endif()

if(MSVC)
    target_compile_options(project_options INTERFACE
        /MP                          # 多进程编译
        $<$<CONFIG:Release>:/Zi>     # Release模式下生成PDB信息
    )
    target_link_libraries(project_options INTERFACE Kernel32)
else()
    target_compile_options(project_options INTERFACE -fPIC)
    find_package(Threads REQUIRED)
    target_link_libraries(project_options INTERFACE Threads::Threads)
endif()

find_package(fmt CONFIG REQUIRED)
<<<<<<< HEAD
target_link_libraries(project_options INTERFACE fmt::fmt)
=======

target_link_libraries(project_options INTERFACE
    fmt::fmt
)
>>>>>>> feature/loghandle

add_subdirectory(xyzlog)
add_subdirectory(test)
add_subdirectory(ceshi)