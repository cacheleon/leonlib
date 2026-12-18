#include <leon/slot_map.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

using map_type = leon::slot_map<std::string>;
using key = map_type::key;

struct throws_on_construction {
    explicit throws_on_construction(bool fail) {
        if (fail) {
            throw std::runtime_error("boom");
        }
    }
};

} // namespace

TEST_SUITE("slot_map") {

TEST_CASE("insert, get, at and contains") {
    map_type map;
    const key a = map.insert("a");
    const key b = map.emplace(3, 'b');

    CHECK(map.size() == 2);
    REQUIRE(map.get(a) != nullptr);
    CHECK(*map.get(a) == "a");
    CHECK(map.at(b) == "bbb");
    CHECK(map.contains(a));

    map.at(a) += "!";
    CHECK(map.at(a) == "a!");

    const map_type& const_map = map;
    CHECK(const_map.at(a) == "a!");
    CHECK(*const_map.get(b) == "bbb");
}

TEST_CASE("default and made-up keys are rejected") {
    map_type map;
    CHECK_FALSE(map.contains(key{}));
    CHECK_FALSE(map.erase(key{}));

    const key a = map.insert("a");
    CHECK_FALSE(map.contains(key{})); // same slot as `a`, but generation 0
    CHECK_FALSE(map.contains(key{a.index, a.generation + 1}));
    CHECK_FALSE(map.contains(key{a.index + 1, a.generation}));
    CHECK(map.get(key{}) == nullptr);
    CHECK_THROWS_AS((void)map.at(key{}), std::out_of_range);
}

TEST_CASE("erased keys stay invalid after their slot is reused") {
    map_type map;
    const key old_key = map.insert("old");
    CHECK(map.erase(old_key));
    CHECK_FALSE(map.erase(old_key));
    CHECK_FALSE(map.contains(old_key));
    CHECK(map.empty());

    const key new_key = map.insert("new");
    CHECK(new_key.index == old_key.index); // the slot is reused...
    CHECK(new_key != old_key);             // ...with a new generation
    CHECK_FALSE(map.contains(old_key));
    CHECK(map.at(new_key) == "new");
}

TEST_CASE("elements stay contiguous and key_at finds their keys") {
    map_type map;
    std::vector<key> keys;
    for (int i = 0; i < 10; ++i) {
        keys.push_back(map.insert(std::to_string(i)));
    }
    CHECK(map.erase(keys[0]));
    CHECK(map.erase(keys[5]));
    CHECK(map.erase(keys[9]));

    std::vector<std::string> seen(map.begin(), map.end());
    std::ranges::sort(seen);
    CHECK(seen == std::vector<std::string>{"1", "2", "3", "4", "6", "7", "8"});
    CHECK(map.end() - map.begin() == 7);

    for (std::size_t i = 0; i < map.size(); ++i) {
        CHECK(&map.at(map.key_at(i)) == map.data() + i);
    }
}

TEST_CASE("clear invalidates every key") {
    map_type map;
    const key a = map.insert("a");
    const key b = map.insert("b");
    map.clear();
    CHECK(map.empty());
    CHECK_FALSE(map.contains(a));
    CHECK_FALSE(map.contains(b));

    const key c = map.insert("c");
    CHECK(map.at(c) == "c");
    CHECK_FALSE(map.contains(a));
    CHECK_FALSE(map.contains(b));
}

TEST_CASE("move-only types without a default constructor") {
    leon::slot_map<std::unique_ptr<int>> map;
    const auto k = map.insert(std::make_unique<int>(73));
    const auto other = map.insert(std::make_unique<int>(1));
    CHECK(map.erase(other));
    CHECK(*map.at(k) == 73);
}

TEST_CASE("a throwing constructor leaves the map unchanged") {
    leon::slot_map<throws_on_construction> map;
    const auto a = map.emplace(false);
    CHECK_THROWS_AS(map.emplace(true), std::runtime_error);
    CHECK(map.size() == 1);
    CHECK(map.contains(a));

    CHECK(map.erase(a));
    CHECK_THROWS_AS(map.emplace(true), std::runtime_error); // reusing a freed slot
    const auto b = map.emplace(false);
    CHECK(map.contains(b));
    CHECK(map.size() == 1);
}

TEST_CASE("keys work in unordered containers") {
    map_type map;
    std::unordered_set<key, map_type::key_hash> set;
    for (int i = 0; i < 100; ++i) {
        set.insert(map.insert(std::to_string(i)));
    }
    CHECK(set.size() == 100);
}

TEST_CASE("matches std::unordered_map under random operations") {
    using int_map = leon::slot_map<int>;
    int_map map;
    std::unordered_map<int_map::key, int, int_map::key_hash> model;
    std::vector<int_map::key> live;
    std::vector<int_map::key> dead;
    std::mt19937 rng(12345);

    for (int step = 0; step < 100'000; ++step) {
        const auto action = rng() % 4;
        if (action <= 1 || live.empty()) {
            const int value = static_cast<int>(rng());
            const auto k = map.insert(value);
            REQUIRE(model.find(k) == model.end());
            model[k] = value;
            live.push_back(k);
        } else if (action == 2) {
            const std::size_t i = rng() % live.size();
            const auto k = live[i];
            REQUIRE(map.erase(k));
            model.erase(k);
            live[i] = live.back();
            live.pop_back();
            dead.push_back(k);
        } else {
            const auto k = live[rng() % live.size()];
            REQUIRE(map.get(k) != nullptr);
            REQUIRE(*map.get(k) == model.at(k));
            if (!dead.empty()) {
                REQUIRE_FALSE(map.contains(dead[rng() % dead.size()]));
            }
        }
        REQUIRE(map.size() == model.size());
    }

    for (std::size_t i = 0; i < map.size(); ++i) {
        CHECK(map.data()[i] == model.at(map.key_at(i)));
    }
}

} // TEST_SUITE("slot_map")
