cmake_minimum_required(VERSION 3.20)
project(plots LANGUAGES CXX)

add_library(plots INTERFACE)
target_include_directories(plots INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(plots INTERFACE cxx_std_23)

# The backend and the tests use short names, such as "figure.h" and "backend/stroke.h".
# Our plots/implot.h has the same file name as ImPlot's own header. -iquote limits the short names to
# "quoted" includes, so <implot.h> still finds ImPlot.
function(plots_use_short_includes target)
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}")
    target_compile_options(${target} PRIVATE "SHELL:-iquote \"${PROJECT_SOURCE_DIR}/include/plots\"")
endfunction()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

option(PLOTS_GUI "Build ImPlot and ImPlot3D rendering" OFF)
option(PLOTS_PLOTLY "Build Plotly pages for the browser" OFF)
if(PLOTS_PLOTLY OR PLOTS_GUI) # The window part writes .html files with Plotly.
    add_subdirectory(backend/plotly)
endif()
if(PLOTS_GUI)
    add_subdirectory(backend/implot)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
