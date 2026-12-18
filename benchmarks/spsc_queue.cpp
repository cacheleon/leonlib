#include <leon/spsc_queue.hpp>

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <thread>

namespace {

constexpr std::size_t items_per_run = 1'000'000;

// Baseline: what you would write without a lock-free queue.
template <typename T>
class mutex_queue {
public:
    explicit mutex_queue(std::size_t capacity) : capacity_(capacity) {}

    bool try_push(T value) {
        const std::scoped_lock lock(mutex_);
        if (items_.size() == capacity_) {
            return false;
        }
        items_.push_back(value);
        return true;
    }

    std::optional<T> try_pop() {
        const std::scoped_lock lock(mutex_);
        if (items_.empty()) {
            return std::nullopt;
        }
        T value = items_.front();
        items_.pop_front();
        return value;
    }

private:
    std::mutex mutex_;
    std::deque<T> items_;
    std::size_t capacity_;
};

template <typename Queue>
void producer_consumer(benchmark::State& state) {
    const auto capacity = static_cast<std::size_t>(state.range(0));
    for (auto _ : state) {
        Queue queue(capacity);
        std::thread producer([&queue] {
            for (std::uint64_t i = 0; i < items_per_run; ++i) {
                while (!queue.try_push(i)) {
                }
            }
        });
        std::uint64_t checksum = 0;
        for (std::size_t received = 0; received < items_per_run;) {
            if (auto value = queue.try_pop()) {
                checksum += *value;
                ++received;
            }
        }
        producer.join();
        benchmark::DoNotOptimize(checksum);
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(items_per_run));
}

void spsc_queue_throughput(benchmark::State& state) {
    producer_consumer<leon::spsc_queue<std::uint64_t>>(state);
}

void mutex_queue_throughput(benchmark::State& state) {
    producer_consumer<mutex_queue<std::uint64_t>>(state);
}

void spsc_queue_single_thread(benchmark::State& state) {
    leon::spsc_queue<std::uint64_t> queue(1024);
    std::uint64_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(queue.try_push(i++));
        benchmark::DoNotOptimize(queue.try_pop());
    }
    state.SetItemsProcessed(state.iterations());
}

} // namespace

BENCHMARK(spsc_queue_throughput)->Arg(64)->Arg(1024)->Arg(16384)->UseRealTime();
BENCHMARK(mutex_queue_throughput)->Arg(1024)->UseRealTime();
BENCHMARK(spsc_queue_single_thread);
