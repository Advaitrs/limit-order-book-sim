#pragma once

#include <cstddef>
#include <new>
#include <utility>
#include <vector>

namespace lob {

// Fixed-size object pool: O(1) allocate / free via intrusive free list.
// Not thread-safe. Intended for Order nodes owned by a single matching thread.
template <typename T>
class MemoryPool {
public:
    explicit MemoryPool(std::size_t initial_capacity = 1024) {
        grow(initial_capacity == 0 ? 1 : initial_capacity);
    }

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

    template <typename... Args>
    T* allocate(Args&&... args) {
        if (free_list_ == nullptr) {
            grow(blocks_.empty() ? 1024 : blocks_.back().size() * 2);
        }
        Node* node = free_list_;
        free_list_ = node->next;
        return new (&node->storage) T(std::forward<Args>(args)...);
    }

    void deallocate(T* ptr) {
        if (ptr == nullptr) {
            return;
        }
        ptr->~T();
        auto* node = reinterpret_cast<Node*>(ptr);
        node->next = free_list_;
        free_list_ = node;
    }

    std::size_t capacity() const {
        std::size_t total = 0;
        for (const auto& block : blocks_) {
            total += block.size();
        }
        return total;
    }

private:
    union Node {
        Node* next;
        alignas(T) unsigned char storage[sizeof(T)];
    };

    void grow(std::size_t count) {
        blocks_.emplace_back(count);
        auto& block = blocks_.back();
        for (std::size_t i = 0; i < count; ++i) {
            Node* node = &block[i];
            node->next = free_list_;
            free_list_ = node;
        }
    }

    Node* free_list_{nullptr};
    std::vector<std::vector<Node>> blocks_;
};

}  // namespace lob
