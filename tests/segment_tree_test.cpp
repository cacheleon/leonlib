#include <leon/functional.hpp>
#include <leon/segment_tree.hpp>

#include <doctest/doctest.h>

#include <climits>
#include <cstddef>
#include <list>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

template <typename Tree, typename T, typename Op>
void check_all_ranges(const Tree& tree, const std::vector<T>& values, const T& identity, Op op) {
    for (std::size_t l = 0; l <= values.size(); ++l) {
        T expected = identity;
        CHECK(tree.query(l, l) == identity);
        for (std::size_t r = l; r < values.size(); ++r) {
            expected = op(expected, values[r]);
            CHECK(tree.query(l, r + 1) == expected);
        }
    }
    T total = identity;
    for (const T& v : values) {
        total = op(total, v);
    }
    CHECK(tree.all() == total);
}

} // namespace

TEST_SUITE("segment_tree") {

TEST_CASE("sums: every range, every size, after every update") {
    std::mt19937 rng(7);
    for (std::size_t n = 0; n <= 33; ++n) {
        std::vector<long long> values(n);
        for (auto& v : values) {
            v = static_cast<long long>(rng() % 201) - 100;
        }
        leon::segment_tree<long long> tree(values);
        CHECK(tree.size() == n);
        check_all_ranges(tree, values, 0LL, std::plus<>{});

        for (std::size_t i = 0; i < n; ++i) {
            values[i] = static_cast<long long>(rng() % 201) - 100;
            tree.set(i, values[i]);
            CHECK(tree[i] == values[i]);
        }
        check_all_ranges(tree, values, 0LL, std::plus<>{});
    }
}

TEST_CASE("keeps left-to-right order for non-commutative operations") {
    const std::vector<std::string> words{"a", "b", "c", "d", "e", "f", "g"};
    leon::segment_tree<std::string> tree(words);
    CHECK(tree.query(1, 5) == "bcde");
    CHECK(tree.all() == "abcdefg");
    tree.set(3, "X");
    CHECK(tree.query(0, 7) == "abcXefg");
    CHECK(tree.query(2, 4) == "cX");
}

TEST_CASE("min and max with leon::minimum and leon::maximum") {
    const std::vector<int> values{5, 3, 8, 1, 9, 2};
    leon::segment_tree<int, leon::minimum> mins(values, INT_MAX);
    leon::segment_tree<int, leon::maximum> maxes(values, INT_MIN);
    check_all_ranges(mins, values, INT_MAX, leon::minimum{});
    check_all_ranges(maxes, values, INT_MIN, leon::maximum{});
    CHECK(mins.query(0, 3) == 3);
    CHECK(maxes.query(2, 6) == 9);
}

TEST_CASE("constructors") {
    leon::segment_tree<int> five_zeros(5);
    CHECK(five_zeros.size() == 5);
    CHECK(five_zeros.all() == 0);

    leon::segment_tree<int> one_five({5}); // a list, not a size
    CHECK(one_five.size() == 1);
    CHECK(one_five[0] == 5);

    leon::segment_tree<int> from_list(std::list<int>{1, 2, 3});
    CHECK(from_list.all() == 6);

    leon::segment_tree<int, leon::minimum> filled(4, INT_MAX);
    CHECK(filled.all() == INT_MAX);
    filled.set(2, 7);
    CHECK(filled.all() == 7);

    leon::segment_tree<int> empty(0);
    CHECK(empty.empty());
    CHECK(empty.query(0, 0) == 0);
    CHECK(empty.all() == 0);
}

TEST_CASE("modify") {
    leon::segment_tree<int> tree({1, 2, 3});
    tree.modify(1, [](int x) { return x * 10; });
    CHECK(tree[1] == 20);
    CHECK(tree.all() == 24);
}

TEST_CASE("bounds are checked") {
    leon::segment_tree<int> tree({1, 2, 3, 4});
    CHECK_THROWS_AS(tree.set(4, 1), std::out_of_range);
    CHECK_THROWS_AS((void)tree[4], std::out_of_range);
    CHECK_THROWS_AS((void)tree.query(0, 5), std::out_of_range);
    CHECK_THROWS_AS((void)tree.query(3, 2), std::out_of_range);
    CHECK_THROWS_AS((void)tree.max_right(5, [](int) { return true; }), std::out_of_range);
    CHECK_THROWS_AS((void)tree.min_left(5, [](int) { return true; }), std::out_of_range);
}

TEST_CASE("max_right and min_left match brute force") {
    std::mt19937 rng(99);
    for (std::size_t n = 0; n <= 20; ++n) {
        std::vector<int> values(n);
        for (auto& v : values) {
            v = static_cast<int>(rng() % 10);
        }
        leon::segment_tree<int> tree(values);

        for (int limit = 0; limit <= 40; limit += 3) {
            const auto fits = [limit](int sum) { return sum <= limit; };
            for (std::size_t l = 0; l <= n; ++l) {
                std::size_t expected = l;
                int sum = 0;
                while (expected < n && sum + values[expected] <= limit) {
                    sum += values[expected++];
                }
                CHECK(tree.max_right(l, fits) == expected);
            }
            for (std::size_t r = 0; r <= n; ++r) {
                std::size_t expected = r;
                int sum = 0;
                while (expected > 0 && sum + values[expected - 1] <= limit) {
                    sum += values[--expected];
                }
                CHECK(tree.min_left(r, fits) == expected);
            }
        }
    }
}

} // TEST_SUITE("segment_tree")
