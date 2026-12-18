FetchContent_Declare(doctest
    URL https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz
    URL_HASH SHA256=174ebc4e769928959614789c5b4e9c3d0a0f81a62bb608756b127bfebfb21331
    SYSTEM)
set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(doctest)
find_package(Threads REQUIRED)

# Every header must compile on its own (and survive being included twice).
set(header_checks "")
foreach(header IN LISTS LEONLIB_HEADERS)
    file(RELATIVE_PATH relative "${PROJECT_SOURCE_DIR}/include" "${header}")
    string(MAKE_C_IDENTIFIER "${relative}" name)
    set(check "${CMAKE_CURRENT_BINARY_DIR}/header_checks/${name}.cpp")
    file(CONFIGURE OUTPUT "${check}"
        CONTENT "#include <${relative}>\n#include <${relative}>\n")
    list(APPEND header_checks "${check}")
endforeach()

# All *_test.cpp files go into one executable; each TEST_CASE becomes its own CTest test.
file(GLOB test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp")
add_executable(leonlib_tests main.cpp ${test_sources} ${header_checks})
target_link_libraries(leonlib_tests PRIVATE
    leonlib::leonlib leonlib_dev doctest::doctest Threads::Threads)

include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")
doctest_discover_tests(leonlib_tests)
