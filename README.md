# leonlib

My own header-only C++20 data structures and algorithms: faster or more convenient
versions of things the standard library doesn't have, written to be dropped into other
projects.

```cpp
#include <leon/slot_map.hpp>

leon::slot_map<order> orders;
auto key = orders.insert(order{1001, 25, 101.50});
orders.at(key).quantity -= 5;
orders.erase(key);
orders.contains(key); // false, even after the slot is reused
```

## What's in it

| Header | What | Cost |
|---|---|---|
| `leon/slot_map.hpp` | `slot_map<T>`: stable keys to elements stored contiguously. Old keys stay invalid after their element is erased. | insert, erase, lookup O(1); iteration over a plain array |
| `leon/spsc_queue.hpp` | `spsc_queue<T>`: bounded lock-free queue for one producer thread and one consumer thread. | push, pop O(1), no locks or allocation after construction |
| `leon/segment_tree.hpp` | `segment_tree<T, Op>`: point updates and range queries for any monoid (sum, min, max, string concatenation, matrix product, …), plus `max_right` / `min_left` binary search. | update, query O(log n); whole range O(1) |
| `leon/functional.hpp` | `minimum`, `maximum`: function objects to pass as `Op`. | |

Everything is in namespace `leon`. Each header includes what it needs, so include only
the ones you use.

## Using it in another project

It's header-only, so any of these work. Pick one.

**FetchContent** (easiest: CMake downloads it at configure time):

```cmake
include(FetchContent)
FetchContent_Declare(leonlib
    GIT_REPOSITORY https://github.com/cacheleon/leonlib.git
    GIT_TAG main) # or a commit hash, to pin a version
FetchContent_MakeAvailable(leonlib)

target_link_libraries(my_app PRIVATE leonlib::leonlib)
```

**A copy inside your repo** (submodule, or just a folder):

```cmake
add_subdirectory(third_party/leonlib)
target_link_libraries(my_app PRIVATE leonlib::leonlib)
```

**Installed once, used everywhere:**

```sh
cmake -S . -B build/install -DLEONLIB_BUILD_TESTS=OFF -DLEONLIB_BUILD_EXAMPLES=OFF
cmake --install build/install --prefix ~/.local
```

```cmake
find_package(leonlib 0.2 REQUIRED) # configure with -DCMAKE_PREFIX_PATH=~/.local if needed
target_link_libraries(my_app PRIVATE leonlib::leonlib)
```

**Without CMake:** add `include/` to the include path (`-I path/to/leonlib/include`) and
compile with `-std=c++20`.

Used from another project, leonlib only adds the library target: it doesn't build its tests or
examples, download anything, or change your warning flags.

## The structures

### `slot_map<T>`

```cpp
leon::slot_map<std::string> names;
auto k = names.insert("ada");   // or names.emplace(args...)
names.get(k);                   // std::string*, nullptr if k is stale
names.at(k);                    // std::string&, throws std::out_of_range if k is stale
names.contains(k);
names.erase(k);                 // false if k was already invalid
for (auto& name : names) {}     // contiguous, unordered
names.key_at(i);                // key of the element at position i
std::unordered_set<decltype(k), decltype(names)::key_hash> keys;
```

Hold keys, not pointers: insert and erase move elements around (erase fills the hole with the
last element). Keys are 8 bytes. A default-constructed key is never valid.

### `spsc_queue<T>`

```cpp
leon::spsc_queue<message> queue(1024); // capacity rounds up to a power of two

// producer thread
queue.try_push(msg);               // false if full
queue.try_emplace(args...);

// consumer thread
if (message* m = queue.front()) {  // peek without moving
    handle(*m);
    queue.pop();
}
std::optional<message> m = queue.try_pop();
```

Exactly one thread may push and exactly one may pop. It is not a general concurrent queue.
Elements are constructed when pushed and destroyed when popped, so `T` needs no default
constructor.

**Bigger isn't faster.** With a buffer larger than the L1 cache, the consumer tends to catch
up with the producer, and then both keep working on the same cache line. On an M4 Max,
throughput drops from ~200–370M items/s at 64–1024 slots to ~30M at 16384. Size it for
the bursts you expect.

### `segment_tree<T, Op>`

```cpp
leon::segment_tree<long long> sums(values);                     // Op = std::plus, identity 0
leon::segment_tree<int, leon::minimum> lows(values, INT_MAX);   // identity is the 2nd argument
leon::segment_tree<int> zeros(n);                               // n copies of the identity

sums.query(l, r);       // op over [l, r), half-open
sums.all();
sums.set(i, x);
sums.modify(i, [](long long v) { return v + 5; });
sums[i];
sums.max_right(l, [&](long long s) { return s <= k; }); // largest r with sum of [l, r) <= k
```

`Op` must be associative and the identity must really be an identity. It doesn't need to
be commutative: order is kept. Watch out: `segment_tree<int> t({5})` is one element
with value 5, `t(5)` is five elements.

## Performance

Apple M4 Max, Release build, `build/release/benchmarks/bench_*`:

| Benchmark | leonlib | Baseline |
|---|---|---|
| SPSC queue, 2 threads, 64 slots | 323M items/s | mutex + `std::deque`: 10M items/s |
| SPSC queue, 2 threads, 1024 slots | 180M items/s | the old ring buffer from this repo: 17M items/s |
| slot map insert, 65 536 items | 218M/s | `unordered_map` with an id counter: 70M/s |
| slot map random lookup, 1M items | 0.84 ns | `unordered_map`: 6.7 ns |
| slot map iterate, 65 536 items | 14.6G items/s | `unordered_map`: 0.9G items/s |
| segment tree query, 1M elements | 82 ns | |
| segment tree point update, 1M elements | 24 ns | |

## Working on it

```sh
cmake --workflow --preset dev    # configure, build and run every test (Debug, -Werror)
```

| Preset | For |
|---|---|
| `dev` | everyday work: Debug, all warnings as errors |
| `asan` | AddressSanitizer + UndefinedBehaviorSanitizer |
| `tsan` | ThreadSanitizer: run it after touching anything concurrent |
| `release` | optimised build plus the benchmarks (Google Benchmark is downloaded) |

Use them as `cmake --preset <p> && cmake --build --preset <p> && ctest --preset <p>`.
Each one builds into `build/<p>/`.

**Adding something new:** `scripts/new fenwick_tree` creates
`include/leon/fenwick_tree.hpp`, `tests/fenwick_tree_test.cpp` and
`examples/fenwick_tree.cpp`. Nothing to register: CMake picks up every header, every
`tests/*_test.cpp`, `examples/*.cpp` and `benchmarks/*.cpp` on the next build. Every header
is also compiled on its own to catch missing includes, and every example is run as a test.

Conventions: std-style `snake_case` names, half-open ranges, `[[nodiscard]]` on queries,
`std::out_of_range` for bad indices or keys, and tests that compare against a brute-force
or standard-library version. Format with `clang-format -i` (config in `.clang-format`).

CI runs the tests with GCC and Clang on Linux and macOS (arm64), both sanitizer
presets, the benchmarks (as a smoke test), and a small project in `tests/consumer` that uses
the library through `add_subdirectory` and through `find_package`.
