cmake_minimum_required(VERSION 3.25)
project(leonlib
    VERSION 0.2.0
    DESCRIPTION "Header-only C++20 data structures and algorithms"
    HOMEPAGE_URL "https://github.com/cacheleon/leonlib"
    LANGUAGES CXX)

# Tests, examples and install rules default to ON only when leonlib is the top-level
# project, so add_subdirectory() / FetchContent users just get the library.
option(LEONLIB_BUILD_TESTS "Build the tests (downloads doctest)" ${PROJECT_IS_TOP_LEVEL})
option(LEONLIB_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(LEONLIB_BUILD_BENCHMARKS "Build the benchmarks (downloads Google Benchmark)" OFF)
option(LEONLIB_INSTALL "Generate install rules" ${PROJECT_IS_TOP_LEVEL})
option(LEONLIB_WARNINGS_AS_ERRORS "Treat warnings in tests/examples/benchmarks as errors" OFF)
set(LEONLIB_SANITIZERS "" CACHE STRING
    "Sanitizers for tests/examples, e.g. address,undefined or thread (GCC/Clang only)")

# The library -------------------------------------------------------------------------------

add_library(leonlib INTERFACE)
add_library(leonlib::leonlib ALIAS leonlib)
file(GLOB_RECURSE LEONLIB_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/leon/*.hpp")
target_sources(leonlib INTERFACE
    FILE_SET HEADERS BASE_DIRS include FILES ${LEONLIB_HEADERS})
target_compile_features(leonlib INTERFACE cxx_std_20)

# Everything else ---------------------------------------------------------------------------

if(LEONLIB_BUILD_TESTS OR LEONLIB_BUILD_EXAMPLES OR LEONLIB_BUILD_BENCHMARKS)
    include(cmake/dev.cmake)
endif()

if(LEONLIB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(LEONLIB_BUILD_EXAMPLES)
    enable_testing()
    add_subdirectory(examples)
endif()

if(LEONLIB_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(LEONLIB_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)
    set(LEONLIB_CMAKE_DIR "${CMAKE_INSTALL_DATADIR}/cmake/leonlib")

    install(TARGETS leonlib EXPORT leonlibTargets FILE_SET HEADERS)
    install(EXPORT leonlibTargets NAMESPACE leonlib:: DESTINATION "${LEONLIB_CMAKE_DIR}")
    configure_package_config_file(cmake/leonlibConfig.cmake.in
        "${PROJECT_BINARY_DIR}/leonlibConfig.cmake"
        INSTALL_DESTINATION "${LEONLIB_CMAKE_DIR}")
    # Before 1.0, minor versions may break the API.
    write_basic_package_version_file("${PROJECT_BINARY_DIR}/leonlibConfigVersion.cmake"
        COMPATIBILITY SameMinorVersion ARCH_INDEPENDENT)
    install(FILES
        "${PROJECT_BINARY_DIR}/leonlibConfig.cmake"
        "${PROJECT_BINARY_DIR}/leonlibConfigVersion.cmake"
        DESTINATION "${LEONLIB_CMAKE_DIR}")
endif()
