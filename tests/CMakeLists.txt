cmake_minimum_required(VERSION 3.16)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(lob_tests
    test_order_book.cpp
    test_memory_pool.cpp
    test_lock_free_queue.cpp
)
target_link_libraries(lob_tests PRIVATE lob GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(lob_tests)
