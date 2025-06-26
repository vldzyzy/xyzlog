add_executable(test test.cc)


target_link_libraries(test PRIVATE
    project_options
    xyzlog::xyzlog
)