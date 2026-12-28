cmake_minimum_required(VERSION 3.20)
project(plots LANGUAGES CXX)

add_library(plots INTERFACE)
target_include_directories(plots INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(plots INTERFACE cxx_std_23)

# The backend and the tests use short names, such as "figure.h" and "backend/stroke.h".
set(plots_private_includes "${CMAKE_CURRENT_SOURCE_DIR}/include/plots" "${CMAKE_CURRENT_SOURCE_DIR}")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

option(PLOTS_GUI "Build ImPlot and ImPlot3D rendering" OFF)
if(PLOTS_GUI)
    add_subdirectory(backend)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
