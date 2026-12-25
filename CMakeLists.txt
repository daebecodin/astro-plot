cmake_minimum_required(VERSION 3.20)
project(astro_plot LANGUAGES CXX)

add_library(astro_plot INTERFACE)
target_compile_features(astro_plot INTERFACE cxx_std_20)
target_include_directories(astro_plot INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

option(ASTRO_PLOT_HDF5 "Enable HDF5 storage support" OFF)
if(ASTRO_PLOT_HDF5)
    enable_language(C)
    find_package(HighFive 3 CONFIG REQUIRED)
    add_library(astro_plot_hdf5 INTERFACE)
    target_link_libraries(astro_plot_hdf5 INTERFACE astro_plot HighFive::HighFive)
endif()

# Give clangd a compile command while the project is header-only.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # Exercise the minimum supported standard even with a newer Conan profile.
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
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
