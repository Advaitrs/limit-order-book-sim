#include <gtest/gtest.h>

#include "lob/memory_pool.hpp"

#include <string>

using lob::MemoryPool;

TEST(MemoryPool, AllocateAndDeallocate) {
    MemoryPool<int> pool(4);

    int* a = pool.allocate(1);
    int* b = pool.allocate(2);
    ASSERT_NE(a, nullptr);
    ASSERT_NE(b, nullptr);
    EXPECT_EQ(*a, 1);
    EXPECT_EQ(*b, 2);

    pool.deallocate(a);
    int* c = pool.allocate(3);
    EXPECT_EQ(*c, 3);

    pool.deallocate(b);
    pool.deallocate(c);
}

TEST(MemoryPool, GrowsWhenExhausted) {
    MemoryPool<std::string> pool(2);
    const auto initial = pool.capacity();

    auto* a = pool.allocate("a");
    auto* b = pool.allocate("b");
    auto* c = pool.allocate("c");  // forces grow

    EXPECT_GT(pool.capacity(), initial);
    EXPECT_EQ(*a, "a");
    EXPECT_EQ(*b, "b");
    EXPECT_EQ(*c, "c");

    pool.deallocate(a);
    pool.deallocate(b);
    pool.deallocate(c);
}
