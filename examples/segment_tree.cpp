// Range sums and range minimums with point updates.
#include <leon/functional.hpp>
#include <leon/segment_tree.hpp>

#include <climits>
#include <iostream>
#include <vector>

int main() {
    const std::vector<int> prices{7, 3, 9, 4, 6, 2, 8};

    leon::segment_tree<long long> sums(prices);
    leon::segment_tree<int, leon::minimum> lows(prices, INT_MAX);

    std::cout << "sum of [1, 4): " << sums.query(1, 4) << '\n'; // 3 + 9 + 4 = 16
    std::cout << "min of [2, 6): " << lows.query(2, 6) << '\n'; // 2

    sums.set(2, 1);
    lows.set(2, 1);
    std::cout << "after setting [2] = 1: sum " << sums.all() << ", min " << lows.all() << '\n';

    // How far can we go from index 0 before the running sum exceeds 15?
    const auto end = sums.max_right(0, [](long long sum) { return sum <= 15; });
    std::cout << "prefix with sum <= 15 ends at " << end << '\n';
}
