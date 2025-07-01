set(IS_LEARN false)

if(${IS_LEARN})
    add_executable(test learn.cc)
else()
    add_executable(test test.cc)
endif()

target_include_directories(test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(test PRIVATE
    project_options
    xyzlog::xyzlog
)