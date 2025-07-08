find_package(GTest CONFIG REQUIRED)

add_executable(test_threadpool test_threadpool.cc)

target_link_libraries(test_threadpool PRIVATE
    project_options
    xyzlog::xyzlog
    GTest::gtest
    GTest::gtest_main
)
