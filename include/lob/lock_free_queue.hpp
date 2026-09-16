#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace lob {

// Single-producer / single-consumer lock-free ring buffer.
// Capacity must be a power of two.
template <typename T>
class LockFreeQueue {
public:
    explicit LockFreeQueue(std::size_t capacity_pow2)
        : capacity_(next_pow2(capacity_pow2)),
          mask_(capacity_ - 1),
          buffer_(capacity_) {}

    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;

    std::size_t capacity() const { return capacity_; }

    bool try_push(const T& value) {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto next = (head + 1) & mask_;
        if (next == tail_.load(std::memory_order_acquire)) {
            return false;  // full
        }
        buffer_[head] = value;
        head_.store(next, std::memory_order_release);
        return true;
    }

    bool try_push(T&& value) {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto next = (head + 1) & mask_;
        if (next == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        buffer_[head] = std::move(value);
        head_.store(next, std::memory_order_release);
        return true;
    }

    bool try_pop(T& out) {
        const auto tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return false;  // empty
        }
        out = std::move(buffer_[tail]);
        tail_.store((tail + 1) & mask_, std::memory_order_release);
        return true;
    }

    std::optional<T> try_pop() {
        T value{};
        if (!try_pop(value)) {
            return std::nullopt;
        }
        return value;
    }

    bool empty() const {
        return head_.load(std::memory_order_acquire) ==
               tail_.load(std::memory_order_acquire);
    }

private:
    static std::size_t next_pow2(std::size_t n) {
        if (n < 2) {
            return 2;
        }
        --n;
        n |= n >> 1;
        n |= n >> 2;
        n |= n >> 4;
        n |= n >> 8;
        n |= n >> 16;
#if SIZE_MAX > 0xffffffffu
        n |= n >> 32;
#endif
        return n + 1;
    }

    const std::size_t capacity_;
    const std::size_t mask_;
    std::vector<T> buffer_;
    alignas(64) std::atomic<std::size_t> head_{0};  // producer write index
    alignas(64) std::atomic<std::size_t> tail_{0};  // consumer read index
};

}  // namespace lob
