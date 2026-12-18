# A tiny project that uses leonlib the way other projects will. CI builds it twice:
#   -DLEONLIB_SOURCE_DIR=<repo>         through add_subdirectory (like FetchContent)
#   -DCMAKE_PREFIX_PATH=<install dir>   through find_package after `cmake --install`
cmake_minimum_required(VERSION 3.25)
project(leonlib_consumer LANGUAGES CXX)

if(LEONLIB_SOURCE_DIR)
    add_subdirectory("${LEONLIB_SOURCE_DIR}" leonlib)
    if(TARGET leonlib_tests OR TARGET leonlib_dev)
        message(FATAL_ERROR "leonlib built its own tests inside another project")
    endif()
else()
    find_package(leonlib 0.2 REQUIRED)
endif()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE leonlib::leonlib)

enable_testing()
add_test(NAME consumer COMMAND consumer)
