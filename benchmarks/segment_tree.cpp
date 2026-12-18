#include <leon/segment_tree.hpp>

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

namespace {

void segment_tree_query(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    leon::segment_tree<std::int64_t> tree(std::vector<std::int64_t>(n, 1));
    std::mt19937_64 rng(1);
    for (auto _ : state) {
        std::size_t l = rng() % n;
        std::size_t r = rng() % n;
        if (l > r) {
            std::swap(l, r);
        }
        benchmark::DoNotOptimize(tree.query(l, r + 1));
    }
    state.SetItemsProcessed(state.iterations());
}

void segment_tree_set(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    leon::segment_tree<std::int64_t> tree(n);
    std::mt19937_64 rng(1);
    for (auto _ : state) {
        tree.set(rng() % n, static_cast<std::int64_t>(rng() & 0xFFFF));
    }
    auto total = tree.all();
    benchmark::DoNotOptimize(total);
    state.SetItemsProcessed(state.iterations());
}

} // namespace

BENCHMARK(segment_tree_query)->Arg(1 << 10)->Arg(1 << 20);
BENCHMARK(segment_tree_set)->Arg(1 << 10)->Arg(1 << 20);
