#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

namespace leon {

/// Point updates and range queries over a sequence, for any monoid: `op` must be
/// associative and `identity` must satisfy op(identity, x) == op(x, identity) == x.
/// `op` does not have to be commutative (results keep left-to-right order).
///
///     leon::segment_tree<long long> sums(values);                     // +, identity 0
///     leon::segment_tree<int, leon::minimum> mins(values, INT_MAX);   // min
///
/// Ranges are half-open, [l, r). Indices are checked and throw std::out_of_range.
template <typename T, typename Op = std::plus<T>>
class segment_tree {
public:
    using value_type = T;
    using size_type = std::size_t;

    /// n elements, all equal to `identity`.
    explicit segment_tree(size_type n, T identity = T{}, Op op = Op{})
        : size_(n), leaves_(round_up(n)), tree_(2 * leaves_, identity),
          identity_(std::move(identity)), op_(std::move(op)) {}

    /// The elements of `values`, in order. O(n).
    template <std::ranges::input_range R>
        requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    explicit segment_tree(R&& values, T identity = T{}, Op op = Op{})
        : segment_tree(0, std::move(identity), std::move(op)) {
        std::vector<T> elements;
        if constexpr (std::ranges::sized_range<R>) {
            elements.reserve(static_cast<size_type>(std::ranges::size(values)));
        }
        for (auto&& value : std::forward<R>(values)) {
            elements.emplace_back(std::forward<decltype(value)>(value));
        }
        size_ = elements.size();
        leaves_ = round_up(size_);
        tree_.assign(2 * leaves_, identity_);
        std::ranges::move(elements, tree_.begin() + static_cast<std::ptrdiff_t>(leaves_));
        for (size_type node = leaves_ - 1; node > 0; --node) {
            pull(node);
        }
    }

    /// `segment_tree<int> t({4, 1, 3})`. Note: `t({5})` is one element, `t(5)` is five.
    segment_tree(std::initializer_list<T> values, T identity = T{}, Op op = Op{})
        : segment_tree(std::ranges::subrange(values.begin(), values.end()), std::move(identity),
                       std::move(op)) {}

    [[nodiscard]] size_type size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] const T& identity() const noexcept { return identity_; }

    /// Element i.
    [[nodiscard]] const T& operator[](size_type i) const {
        check_index(i);
        return tree_[leaves_ + i];
    }

    /// Sets element i to `value`. O(log n).
    void set(size_type i, T value) {
        check_index(i);
        size_type node = leaves_ + i;
        tree_[node] = std::move(value);
        while ((node >>= 1) != 0) {
            pull(node);
        }
    }

    /// Replaces element i with f(element i), e.g. `t.modify(i, [](int x) { return x + 5; })`.
    template <typename F>
    void modify(size_type i, F&& f) {
        check_index(i);
        set(i, std::invoke(std::forward<F>(f), std::as_const(tree_[leaves_ + i])));
    }

    /// op over elements [l, r), left to right; identity if l == r. O(log n).
    [[nodiscard]] T query(size_type l, size_type r) const {
        if (l > r || r > size_) {
            throw std::out_of_range("leon::segment_tree::query: invalid range");
        }
        T left = identity_;
        T right = identity_;
        for (l += leaves_, r += leaves_; l < r; l >>= 1, r >>= 1) {
            if ((l & 1) != 0) {
                left = op_(left, tree_[l++]);
            }
            if ((r & 1) != 0) {
                right = op_(tree_[--r], right);
            }
        }
        return op_(left, right);
    }

    /// op over every element. O(1).
    [[nodiscard]] const T& all() const noexcept { return tree_[1]; }

    /// The largest r in [l, size()] such that pred(query(l, r)) is true, assuming pred is
    /// monotone (true up to some point, then false) and pred(identity) is true.
    /// Example: the longest stretch starting at l whose sum stays <= k. O(log n).
    template <typename Pred>
    [[nodiscard]] size_type max_right(size_type l, Pred pred) const {
        if (l > size_) {
            throw std::out_of_range("leon::segment_tree::max_right: invalid index");
        }
        if (l == size_) {
            return size_;
        }
        size_type node = l + leaves_;
        T acc = identity_;
        do {
            while ((node & 1) == 0) {
                node >>= 1;
            }
            T combined = op_(acc, tree_[node]);
            if (!pred(std::as_const(combined))) {
                while (node < leaves_) {
                    node <<= 1;
                    T next = op_(acc, tree_[node]);
                    if (pred(std::as_const(next))) {
                        acc = std::move(next);
                        ++node;
                    }
                }
                return node - leaves_;
            }
            acc = std::move(combined);
            ++node;
        } while (!std::has_single_bit(node)); // reached the right edge of the tree
        return size_;
    }

    /// The smallest l in [0, r] such that pred(query(l, r)) is true, assuming pred is
    /// monotone and pred(identity) is true. Mirror image of max_right. O(log n).
    template <typename Pred>
    [[nodiscard]] size_type min_left(size_type r, Pred pred) const {
        if (r > size_) {
            throw std::out_of_range("leon::segment_tree::min_left: invalid index");
        }
        if (r == 0) {
            return 0;
        }
        size_type node = r + leaves_;
        T acc = identity_;
        do {
            --node;
            while (node > 1 && (node & 1) == 1) {
                node >>= 1;
            }
            T combined = op_(tree_[node], acc);
            if (!pred(std::as_const(combined))) {
                while (node < leaves_) {
                    node = (node << 1) | 1;
                    T next = op_(tree_[node], acc);
                    if (pred(std::as_const(next))) {
                        acc = std::move(next);
                        --node;
                    }
                }
                return node + 1 - leaves_;
            }
            acc = std::move(combined);
        } while (!std::has_single_bit(node)); // reached the left edge of the tree
        return 0;
    }

private:
    static size_type round_up(size_type n) { return std::bit_ceil(n == 0 ? size_type{1} : n); }

    void check_index(size_type i) const {
        if (i >= size_) {
            throw std::out_of_range("leon::segment_tree: index out of range");
        }
    }

    void pull(size_type node) { tree_[node] = op_(tree_[2 * node], tree_[(2 * node) + 1]); }

    size_type size_;
    size_type leaves_;    // size_ rounded up to a power of two; the padding holds identity
    std::vector<T> tree_; // 1-based heap layout; tree_[leaves_ + i] is element i
    T identity_;
    [[no_unique_address]] Op op_;
};

} // namespace leon
