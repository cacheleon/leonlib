#pragma once

#include <atomic>
#include <bit>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace leon {

/// Bounded lock-free queue for exactly one producer thread and one consumer thread.
///
/// - Producer side: `try_push`, `try_emplace`.
/// - Consumer side: `front`, `pop`, `try_pop`.
/// - `capacity`, `size` and `empty` may be called from either thread; `size` and `empty`
///   are snapshots that can be stale by the time they return.
///
/// The capacity is rounded up to a power of two. Elements are constructed in place on push
/// and destroyed on pop, so `T` does not need a default constructor. The two indices live on
/// separate cache lines and each side caches the other side's index, so the threads only
/// touch shared cache lines when the queue looks full (producer) or empty (consumer).
template <typename T>
class spsc_queue {
public:
    using value_type = T;
    using size_type = std::size_t;

    explicit spsc_queue(size_type min_capacity)
        : capacity_(round_up_capacity(min_capacity)), mask_(capacity_ - 1),
          slots_(std::allocator<T>{}.allocate(capacity_)) {}

    spsc_queue(const spsc_queue&) = delete;
    spsc_queue& operator=(const spsc_queue&) = delete;
    spsc_queue(spsc_queue&&) = delete;
    spsc_queue& operator=(spsc_queue&&) = delete;

    ~spsc_queue() {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            const size_type head = head_.load(std::memory_order_acquire);
            for (size_type i = tail_.load(std::memory_order_acquire); i != head; ++i) {
                std::destroy_at(slot(i));
            }
        }
        std::allocator<T>{}.deallocate(slots_, capacity_);
    }

    // Producer --------------------------------------------------------------------------------

    /// Constructs an element at the back. Returns false (and constructs nothing) if full.
    template <typename... Args>
    bool try_emplace(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) {
        const size_type head = head_.load(std::memory_order_relaxed);
        if (head - tail_cache_ == capacity_) {
            tail_cache_ = tail_.load(std::memory_order_acquire);
            if (head - tail_cache_ == capacity_) {
                return false;
            }
        }
        std::construct_at(slot(head), std::forward<Args>(args)...);
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    bool try_push(const T& value) noexcept(std::is_nothrow_copy_constructible_v<T>) {
        return try_emplace(value);
    }

    bool try_push(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>) {
        return try_emplace(std::move(value));
    }

    // Consumer --------------------------------------------------------------------------------

    /// The oldest element, or nullptr if the queue is empty.
    [[nodiscard]] T* front() noexcept {
        const size_type tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_cache_) {
            head_cache_ = head_.load(std::memory_order_acquire);
            if (tail == head_cache_) {
                return nullptr;
            }
        }
        return slot(tail);
    }

    /// Destroys the oldest element. Precondition: `front() != nullptr`.
    void pop() noexcept {
        const size_type tail = tail_.load(std::memory_order_relaxed);
        std::destroy_at(slot(tail));
        tail_.store(tail + 1, std::memory_order_release);
    }

    /// Moves the oldest element out, or returns nullopt if the queue is empty.
    [[nodiscard]] std::optional<T> try_pop() noexcept(std::is_nothrow_move_constructible_v<T>) {
        T* item = front();
        if (item == nullptr) {
            return std::nullopt;
        }
        std::optional<T> result(std::move(*item));
        pop();
        return result;
    }

    /// Move-assigns the oldest element to `out`. Returns false if the queue is empty.
    bool try_pop(T& out) noexcept(std::is_nothrow_move_assignable_v<T>) {
        T* item = front();
        if (item == nullptr) {
            return false;
        }
        out = std::move(*item);
        pop();
        return true;
    }

    // Either thread ---------------------------------------------------------------------------

    [[nodiscard]] size_type capacity() const noexcept { return capacity_; }

    [[nodiscard]] size_type size() const noexcept {
        // tail first: head never falls behind a tail value we have already seen.
        const size_type tail = tail_.load(std::memory_order_acquire);
        const size_type head = head_.load(std::memory_order_acquire);
        return head - tail;
    }

    [[nodiscard]] bool empty() const noexcept { return size() == 0; }

private:
    // 128 rather than 64: Apple silicon has 128-byte lines, and x86 prefetches lines in pairs.
    static constexpr std::size_t cache_line = 128;

    static size_type round_up_capacity(size_type n) {
        if (n == 0) {
            throw std::invalid_argument("leon::spsc_queue: capacity must be positive");
        }
        if (n > size_type{1} << (std::numeric_limits<size_type>::digits - 1)) {
            throw std::length_error("leon::spsc_queue: capacity is too large");
        }
        return std::bit_ceil(n);
    }

    T* slot(size_type index) const noexcept { return slots_ + (index & mask_); }

    // Read-only after construction.
    size_type capacity_;
    size_type mask_;
    T* slots_;

    // Written by the producer.
    alignas(cache_line) std::atomic<size_type> head_{0};
    size_type tail_cache_{0};

    // Written by the consumer.
    alignas(cache_line) std::atomic<size_type> tail_{0};
    size_type head_cache_{0};
};

} // namespace leon
