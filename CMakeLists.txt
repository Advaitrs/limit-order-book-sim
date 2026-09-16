cmake_minimum_required(VERSION 3.16)
project(limit_order_book_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LOB_BUILD_TESTS "Build unit tests" ON)
option(LOB_BUILD_BENCH "Build latency benchmarks" ON)

add_library(lob
    src/order_book.cpp
)
target_include_directories(lob PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(lob PRIVATE /W4 /permissive-)
else()
    target_compile_options(lob PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(LOB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(LOB_BUILD_BENCH)
    add_subdirectory(bench)
endif()
