#include <gtest/gtest.h>

#include "lob/lock_free_queue.hpp"

#include <thread>
#include <vector>

using lob::LockFreeQueue;

TEST(LockFreeQueue, PushPopFifo) {
    LockFreeQueue<int> q(8);

    EXPECT_TRUE(q.try_push(1));
    EXPECT_TRUE(q.try_push(2));
    EXPECT_TRUE(q.try_push(3));

    int value = 0;
    ASSERT_TRUE(q.try_pop(value));
    EXPECT_EQ(value, 1);
    ASSERT_TRUE(q.try_pop(value));
    EXPECT_EQ(value, 2);
    ASSERT_TRUE(q.try_pop(value));
    EXPECT_EQ(value, 3);
    EXPECT_FALSE(q.try_pop(value));
}

TEST(LockFreeQueue, ReportsFull) {
    LockFreeQueue<int> q(4);  // usable slots = 3 (one reserved)
    EXPECT_TRUE(q.try_push(1));
    EXPECT_TRUE(q.try_push(2));
    EXPECT_TRUE(q.try_push(3));
    EXPECT_FALSE(q.try_push(4));
}

TEST(LockFreeQueue, SpscConcurrent) {
    constexpr int kCount = 50'000;
    LockFreeQueue<int> q(1024);

    std::thread producer([&] {
        for (int i = 0; i < kCount; ++i) {
            while (!q.try_push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::vector<int> got;
    got.reserve(kCount);
    std::thread consumer([&] {
        int value = 0;
        while (static_cast<int>(got.size()) < kCount) {
            if (q.try_pop(value)) {
                got.push_back(value);
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    ASSERT_EQ(got.size(), static_cast<std::size_t>(kCount));
    for (int i = 0; i < kCount; ++i) {
        EXPECT_EQ(got[static_cast<std::size_t>(i)], i);
    }
}
