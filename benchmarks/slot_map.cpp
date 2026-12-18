#include <leon/slot_map.hpp>

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <unordered_map>
#include <vector>

namespace {

using map_type = leon::slot_map<std::uint64_t>;

// Baseline: an unordered_map from an id counter, the usual way to get stable handles.
struct id_map {
    std::unordered_map<std::uint64_t, std::uint64_t> items;
    std::uint64_t next_id = 0;

    std::uint64_t insert(std::uint64_t value) {
        items.emplace(next_id, value);
        return next_id++;
    }
};

void slot_map_insert(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    for (auto _ : state) {
        map_type map;
        for (std::size_t i = 0; i < n; ++i) {
            benchmark::DoNotOptimize(map.insert(i));
        }
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void unordered_map_insert(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    for (auto _ : state) {
        id_map map;
        for (std::size_t i = 0; i < n; ++i) {
            benchmark::DoNotOptimize(map.insert(i));
        }
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void slot_map_random_get(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    map_type map;
    std::vector<map_type::key> keys;
    for (std::size_t i = 0; i < n; ++i) {
        keys.push_back(map.insert(i));
    }
    std::shuffle(keys.begin(), keys.end(), std::mt19937(1));
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(*map.get(keys[i]));
        i = i + 1 == n ? 0 : i + 1;
    }
    state.SetItemsProcessed(state.iterations());
}

void unordered_map_random_get(benchmark::State& state) {
    const auto n = static_cast<std::size_t>(state.range(0));
    id_map map;
    std::vector<std::uint64_t> keys;
    for (std::size_t i = 0; i < n; ++i) {
        keys.push_back(map.insert(i));
    }
    std::shuffle(keys.begin(), keys.end(), std::mt19937(1));
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(map.items.find(keys[i])->second);
        i = i + 1 == n ? 0 : i + 1;
    }
    state.SetItemsProcessed(state.iterations());
}

void slot_map_iterate(benchmark::State& state) {
    map_type map;
    for (std::int64_t i = 0; i < state.range(0); ++i) {
        map.insert(static_cast<std::uint64_t>(i));
    }
    for (auto _ : state) {
        std::uint64_t sum = 0;
        for (const auto value : map) {
            sum += value;
        }
        benchmark::DoNotOptimize(sum);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void unordered_map_iterate(benchmark::State& state) {
    id_map map;
    for (std::int64_t i = 0; i < state.range(0); ++i) {
        map.insert(static_cast<std::uint64_t>(i));
    }
    for (auto _ : state) {
        std::uint64_t sum = 0;
        for (const auto& [id, value] : map.items) {
            sum += value;
        }
        benchmark::DoNotOptimize(sum);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void slot_map_erase_insert_churn(benchmark::State& state) {
    map_type map;
    std::vector<map_type::key> keys;
    for (std::size_t i = 0; i < 1024; ++i) {
        keys.push_back(map.insert(i));
    }
    std::size_t i = 0;
    for (auto _ : state) {
        map.erase(keys[i]);
        keys[i] = map.insert(i);
        i = (i + 1) & 1023;
    }
    state.SetItemsProcessed(state.iterations());
}

} // namespace

BENCHMARK(slot_map_insert)->Arg(1 << 16);
BENCHMARK(unordered_map_insert)->Arg(1 << 16);
BENCHMARK(slot_map_random_get)->Arg(1 << 10)->Arg(1 << 20);
BENCHMARK(unordered_map_random_get)->Arg(1 << 10)->Arg(1 << 20);
BENCHMARK(slot_map_iterate)->Arg(1 << 16);
BENCHMARK(unordered_map_iterate)->Arg(1 << 16);
BENCHMARK(slot_map_erase_insert_churn);
