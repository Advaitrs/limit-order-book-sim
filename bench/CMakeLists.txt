cmake_minimum_required(VERSION 3.16)

add_executable(match_latency match_latency.cpp)
target_link_libraries(match_latency PRIVATE lob)
