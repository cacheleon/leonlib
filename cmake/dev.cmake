# Settings for leonlib's own tests, examples and benchmarks. Not exported or installed:
# projects that use leonlib choose their own warnings.

add_library(leonlib_dev INTERFACE)

if(MSVC)
    target_compile_options(leonlib_dev INTERFACE /W4 /permissive-)
    if(LEONLIB_WARNINGS_AS_ERRORS)
        target_compile_options(leonlib_dev INTERFACE /WX)
    endif()
else()
    target_compile_options(leonlib_dev INTERFACE
        -Wall -Wextra -Wpedantic
        -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wcast-align
        -Wnon-virtual-dtor -Woverloaded-virtual -Wdouble-promotion -Wformat=2
        -Wimplicit-fallthrough)
    if(LEONLIB_WARNINGS_AS_ERRORS)
        target_compile_options(leonlib_dev INTERFACE -Werror)
    endif()
    if(LEONLIB_SANITIZERS)
        target_compile_options(leonlib_dev INTERFACE
            -fsanitize=${LEONLIB_SANITIZERS} -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_link_options(leonlib_dev INTERFACE -fsanitize=${LEONLIB_SANITIZERS})
    endif()
endif()

include(FetchContent)

# Adds one executable per .cpp file in `dir` matching `glob`, named <prefix><file stem>.
# Usage: leonlib_add_programs(<out-var> <prefix> <glob> <libraries...>)
function(leonlib_add_programs out_var prefix glob)
    file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${glob}")
    set(targets "")
    foreach(source IN LISTS sources)
        get_filename_component(stem "${source}" NAME_WE)
        set(target "${prefix}${stem}")
        add_executable(${target} "${source}")
        target_link_libraries(${target} PRIVATE leonlib::leonlib leonlib_dev ${ARGN})
        list(APPEND targets ${target})
    endforeach()
    set(${out_var} ${targets} PARENT_SCOPE)
endfunction()
