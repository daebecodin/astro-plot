cmake_minimum_required(VERSION 3.20)
project(astro_plot LANGUAGES CXX)

add_library(astro_plot INTERFACE)
target_compile_features(astro_plot INTERFACE cxx_std_20)
target_include_directories(astro_plot INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

# Give clangd a compile command while the project is header-only.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/check_headers.cpp" CONTENT
        "#include \"math/vec.h\"\n#include \"ode/core/ode_fixed.h\"\n")
    add_library(check_headers OBJECT "${CMAKE_CURRENT_BINARY_DIR}/check_headers.cpp")
    target_link_libraries(check_headers PRIVATE astro_plot)

    option(BUILD_TESTING "Build unit tests" OFF)
    if(BUILD_TESTING)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()
