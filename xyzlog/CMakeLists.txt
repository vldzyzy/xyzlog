
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_linux.cc)
    set(UTIL_SRCS utils/sys_util_linux.cc utils/sys_util.cc utils/file_util.cc)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_win.cc)
    set(UTIL_SRCS utils/sys_util_win.cc utils/sys_util.cc utils/file_util.cc)
else()
    message(FATAL_ERROR "Unsupported OS.")
endif()

<<<<<<< HEAD
set(CONTEXT_SRCS context/thread_pool.cc context/executor.cc context/context.cc)

set(SRCS 
    ${MMAP_SRCS}
    ${UTIL_SRCS}
    ${CONTEXT_SRCS}
=======
set(SINK_SRCS sinks/console_sink.cc)
set(FORMATTER_SRCS formatter/default_formatter.cc)

set(SRCS
    log_handle.cc
    ${FORMATTER_SRCS}
    ${MMAP_SRCS}
    ${UTIL_SRCS}
    ${SINK_SRCS}
>>>>>>> feature/loghandle
)

add_library(xyzlog STATIC ${SRCS})
add_library(xyzlog::xyzlog ALIAS xyzlog)

target_include_directories(xyzlog PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(xyzlog PRIVATE
    project_options
)