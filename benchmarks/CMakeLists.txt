set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_WERROR OFF CACHE BOOL "" FORCE)
FetchContent_Declare(benchmark
    URL https://github.com/google/benchmark/archive/refs/tags/v1.10.0.tar.gz
    URL_HASH SHA256=acc5c7c0fbed855c4aaa2d7c3c36fb82b0c15c28f4e151e3f679c2fc0aa404af
    SYSTEM)
FetchContent_MakeAvailable(benchmark)
find_package(Threads REQUIRED)

# Every benchmarks/*.cpp becomes an executable bench_<name>. Build with the release preset.
leonlib_add_programs(benchmarks "bench_" "*.cpp" benchmark::benchmark_main Threads::Threads)
