#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace leon {

/// A container that hands out stable keys for its elements, with O(1) insert, erase and
/// lookup, and elements stored contiguously for fast iteration.
///
/// - A key stays valid until its element is erased (or the map is cleared). After that,
///   lookups with the old key fail even if its slot has been reused for a new element.
/// - Iteration visits the elements in an unspecified order; erasing moves the last element
///   into the hole. Use `key_at(i)` to get the key of the element at position `i`.
/// - Pointers and references to elements are invalidated by insert, erase and clear: hold
///   keys, not pointers. `reserve` avoids reallocation on insert.
/// - Each slot can be reused about two billion times; after that it is retired so a stale
///   key can never match a new element.
template <typename T>
class slot_map {
    using index_type = std::uint32_t;
    static constexpr index_type npos = std::numeric_limits<index_type>::max();

public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = typename std::vector<T>::iterator;
    using const_iterator = typename std::vector<T>::const_iterator;

    struct key {
        index_type index = 0;
        index_type generation = 0; // odd while the element exists; a default key is never valid

        friend bool operator==(const key&, const key&) = default;
    };

    /// Hash for using keys in unordered containers: `std::unordered_set<K, K::hash>`.
    struct key_hash {
        size_type operator()(const key& k) const noexcept {
            return std::hash<std::uint64_t>{}(std::uint64_t{k.index} << 32 | k.generation);
        }
    };

    // Insertion ------------------------------------------------------------------------------

    template <typename... Args>
    key emplace(Args&&... args) {
        if (values_.size() >= max_size()) {
            throw std::length_error("leon::slot_map: too many elements");
        }
        const bool fresh_slot = free_head_ == npos;
        if (fresh_slot) {
            if (slots_.size() >= npos) {
                throw std::length_error("leon::slot_map: out of slots");
            }
            slots_.push_back(slot{});
        }
        const index_type s = fresh_slot ? static_cast<index_type>(slots_.size() - 1) : free_head_;

        try {
            values_.emplace_back(std::forward<Args>(args)...);
            try {
                owner_.push_back(s);
            } catch (...) {
                values_.pop_back();
                throw;
            }
        } catch (...) {
            if (fresh_slot) {
                slots_.pop_back();
            }
            throw;
        }

        slot& sl = slots_[s];
        if (!fresh_slot) {
            free_head_ = sl.index;
        }
        sl.index = static_cast<index_type>(values_.size() - 1);
        ++sl.generation; // even -> odd: occupied
        return key{s, sl.generation};
    }

    key insert(const T& value) { return emplace(value); }
    key insert(T&& value) { return emplace(std::move(value)); }

    // Lookup ---------------------------------------------------------------------------------

    /// The element for `k`, or nullptr if `k` is stale or was never valid.
    [[nodiscard]] T* get(key k) noexcept {
        const slot* sl = find(k);
        return sl ? &values_[sl->index] : nullptr;
    }

    [[nodiscard]] const T* get(key k) const noexcept {
        const slot* sl = find(k);
        return sl ? &values_[sl->index] : nullptr;
    }

    /// Like `get`, but throws std::out_of_range for an invalid key.
    [[nodiscard]] T& at(key k) {
        T* value = get(k);
        if (value == nullptr) {
            throw std::out_of_range("leon::slot_map::at: invalid key");
        }
        return *value;
    }

    [[nodiscard]] const T& at(key k) const {
        const T* value = get(k);
        if (value == nullptr) {
            throw std::out_of_range("leon::slot_map::at: invalid key");
        }
        return *value;
    }

    [[nodiscard]] bool contains(key k) const noexcept { return find(k) != nullptr; }

    /// The key of the element at iteration position `i` (0 <= i < size()).
    [[nodiscard]] key key_at(size_type i) const noexcept {
        const index_type s = owner_[i];
        return key{s, slots_[s].generation};
    }

    // Removal --------------------------------------------------------------------------------

    /// Erases the element for `k`. Returns false if `k` is invalid.
    /// Moves the last element into the hole, so T's move assignment should not throw.
    bool erase(key k) noexcept(std::is_nothrow_move_assignable_v<T>) {
        const slot* found = find(k);
        if (found == nullptr) {
            return false;
        }
        const index_type pos = found->index;
        const auto last = static_cast<index_type>(values_.size() - 1);
        if (pos != last) {
            values_[pos] = std::move(values_[last]);
            owner_[pos] = owner_[last];
            slots_[owner_[pos]].index = pos;
        }
        values_.pop_back();
        owner_.pop_back();
        release(k.index);
        return true;
    }

    /// Erases every element and invalidates every key.
    void clear() noexcept {
        for (const index_type s : owner_) {
            release(s);
        }
        values_.clear();
        owner_.clear();
    }

    // Capacity and iteration -----------------------------------------------------------------

    [[nodiscard]] size_type size() const noexcept { return values_.size(); }
    [[nodiscard]] bool empty() const noexcept { return values_.empty(); }
    [[nodiscard]] static constexpr size_type max_size() noexcept { return npos - 1; }

    void reserve(size_type n) {
        values_.reserve(n);
        owner_.reserve(n);
        slots_.reserve(n);
    }

    [[nodiscard]] T* data() noexcept { return values_.data(); }
    [[nodiscard]] const T* data() const noexcept { return values_.data(); }

    [[nodiscard]] iterator begin() noexcept { return values_.begin(); }
    [[nodiscard]] iterator end() noexcept { return values_.end(); }
    [[nodiscard]] const_iterator begin() const noexcept { return values_.begin(); }
    [[nodiscard]] const_iterator end() const noexcept { return values_.end(); }
    [[nodiscard]] const_iterator cbegin() const noexcept { return values_.cbegin(); }
    [[nodiscard]] const_iterator cend() const noexcept { return values_.cend(); }

private:
    struct slot {
        index_type index = 0;      // position in values_ while occupied, next free slot otherwise
        index_type generation = 0; // odd while occupied
    };

    const slot* find(key k) const noexcept {
        if (k.index >= slots_.size() || (k.generation & 1U) == 0) {
            return nullptr;
        }
        const slot& sl = slots_[k.index];
        return sl.generation == k.generation ? &sl : nullptr;
    }

    // Marks slot `s` free. A slot whose generation wrapped around to 0 is retired instead.
    void release(index_type s) noexcept {
        slot& sl = slots_[s];
        ++sl.generation; // odd -> even: free
        if (sl.generation != 0) {
            sl.index = free_head_;
            free_head_ = s;
        }
    }

    std::vector<T> values_;         // the elements, contiguous
    std::vector<index_type> owner_; // owner_[i]: the slot that points at values_[i]
    std::vector<slot> slots_;       // indexed by key::index
    index_type free_head_ = npos;   // first free slot, linked through slot::index
};

} // namespace leon
