#include <leon/spsc_queue.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

// Counts live objects, and has no default constructor.
struct tracked {
    static inline int live = 0;
    static inline int constructed = 0;

    explicit tracked(int v) : value(v) { ++live, ++constructed; }
    tracked(const tracked& other) : value(other.value) { ++live, ++constructed; }
    tracked(tracked&& other) noexcept : value(other.value) { ++live, ++constructed; }
    tracked& operator=(const tracked&) = default;
    tracked& operator=(tracked&&) = default;
    ~tracked() { --live; }

    int value;
};

struct reset_tracked {
    reset_tracked() { tracked::live = tracked::constructed = 0; }
};

} // namespace

TEST_SUITE("spsc_queue") {

TEST_CASE("capacity is rounded up to a power of two") {
    CHECK(leon::spsc_queue<int>(1).capacity() == 1);
    CHECK(leon::spsc_queue<int>(3).capacity() == 4);
    CHECK(leon::spsc_queue<int>(64).capacity() == 64);
    CHECK(leon::spsc_queue<int>(65).capacity() == 128);
    CHECK_THROWS_AS(leon::spsc_queue<int>(0), std::invalid_argument);
    CHECK_THROWS_AS(leon::spsc_queue<int>(~std::size_t{0}), std::length_error);
}

TEST_CASE("starts empty") {
    leon::spsc_queue<int> q(4);
    CHECK(q.empty());
    CHECK(q.size() == 0);
    CHECK(q.front() == nullptr);
    CHECK_FALSE(q.try_pop().has_value());
    int out = 7;
    CHECK_FALSE(q.try_pop(out));
    CHECK(out == 7);
}

TEST_CASE("is FIFO and rejects pushes when full") {
    leon::spsc_queue<int> q(2);
    CHECK(q.try_push(10));
    CHECK(q.try_push(20));
    CHECK_FALSE(q.try_push(30));
    CHECK(q.size() == 2);

    REQUIRE(q.front() != nullptr);
    CHECK(*q.front() == 10);
    q.pop();
    CHECK(q.try_pop() == 20);
    CHECK(q.empty());
}

TEST_CASE("wraps around many times") {
    leon::spsc_queue<int> q(4);
    int next_in = 0;
    int next_out = 0;
    for (int round = 0; round < 1000; ++round) {
        while (q.try_push(next_in)) {
            ++next_in;
        }
        for (int i = 0; i < 3; ++i) {
            int out = -1;
            REQUIRE(q.try_pop(out));
            CHECK(out == next_out++);
        }
    }
    CHECK(q.size() == static_cast<std::size_t>(next_in - next_out));
}

TEST_CASE("constructs in place, destroys on pop, and needs no default constructor") {
    reset_tracked reset;
    {
        leon::spsc_queue<tracked> q(8);
        CHECK(tracked::constructed == 0); // no slots built up front
        CHECK(q.try_emplace(1));
        CHECK(q.try_emplace(2));
        CHECK(q.try_emplace(3));
        CHECK(tracked::live == 3);

        q.pop();
        CHECK(tracked::live == 2);

        auto value = q.try_pop();
        REQUIRE(value.has_value());
        CHECK(value->value == 2);
    }
    // The queue's destructor destroyed the element still inside it.
    CHECK(tracked::live == 0);
}

TEST_CASE("works with move-only types") {
    leon::spsc_queue<std::unique_ptr<std::string>> q(2);
    CHECK(q.try_push(std::make_unique<std::string>("hello")));
    auto value = q.try_pop();
    REQUIRE(value.has_value());
    CHECK(**value == "hello");
}

TEST_CASE("one producer and one consumer keep order") {
    constexpr int count = 200'000;
    leon::spsc_queue<std::string> q(64);

    std::thread producer([&] {
        for (int i = 0; i < count; ++i) {
            while (!q.try_push(std::to_string(i))) {
                std::this_thread::yield();
            }
        }
    });

    int mismatches = 0;
    for (int expected = 0; expected < count;) {
        std::string value;
        if (!q.try_pop(value)) {
            std::this_thread::yield();
            continue;
        }
        if (value != std::to_string(expected)) {
            ++mismatches;
        }
        ++expected;
    }
    producer.join();

    CHECK(mismatches == 0);
    CHECK(q.empty());
}

} // TEST_SUITE("spsc_queue")
