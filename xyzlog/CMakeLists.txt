

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_linux.cc)
    set(UTIL_SRCS utils/sys_util_linux.cc utils/sys_util.cc utils/file_util.cc)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_win.cc)
    set(UTIL_SRCS utils/sys_util_win.cc utils/sys_util.cc utils/file_util.cc)
else()
    message(FATAL_ERROR "Unsupported OS.")
endif()

set(CONTEXT_SRCS context/thread_pool.cc)

set(SRCS 
    ${MMAP_SRCS}
    ${UTIL_SRCS}
    ${CONTEXT_SRCS}
)

find_package(fmt CONFIG REQUIRED)


add_library(xyzlog STATIC ${SRCS})
add_library(xyzlog::xyzlog ALIAS xyzlog)

target_include_directories(xyzlog PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(xyzlog PRIVATE
    project_options
    fmt::fmt
)