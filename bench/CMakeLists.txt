# 日志写入性能测试
add_executable(bench_log 
    bench_log.cc
    ${PROJECT_SOURCE_DIR}/decode/decode.cc
    ${PROJECT_SOURCE_DIR}/decode/decode_formatter.cc
)
target_link_libraries(bench_log PRIVATE
    xyzlog_private_options
    xyzlog::xyzlog
    xyzlog::proto
)
target_include_directories(bench_log PRIVATE 
    ${PROJECT_SOURCE_DIR}/xyzlog  
    ${PROJECT_SOURCE_DIR}/decode
)


# # 解码速度测试
# add_executable(bench_decode 
#     bench_decode.cc
#     ${PROJECT_SOURCE_DIR}/decode/decode.cc
#     ${PROJECT_SOURCE_DIR}/decode/decode_formatter.cc
# )

# # 链接必要的库
# target_link_libraries(bench_decode PRIVATE
#     xyzlog_private_options
#     xyzlog::xyzlog
#     xyzlog::proto
# )

# # 添加包含目录
# target_include_directories(bench_decode PRIVATE 
#     ${PROJECT_SOURCE_DIR}/xyzlog  
#     ${PROJECT_SOURCE_DIR}/decode
# )