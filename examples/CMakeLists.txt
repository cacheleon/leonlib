find_package(Threads REQUIRED)

# Every examples/*.cpp becomes an executable example_<name>, and CTest runs it as a smoke test.
leonlib_add_programs(examples "example_" "*.cpp" Threads::Threads)
foreach(example IN LISTS examples)
    add_test(NAME "${example}" COMMAND "${example}")
endforeach()
