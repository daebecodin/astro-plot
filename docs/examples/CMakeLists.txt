# Build the programs of the documentation, and run them to draw their plots again:
#
#   conan install docs/examples -of build/docs --build=missing
#   cmake -S docs/examples -B build/docs -DCMAKE_TOOLCHAIN_FILE=build/docs/conan_toolchain.cmake \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/docs --target docs_plots
cmake_minimum_required(VERSION 3.23)
project(docs_examples LANGUAGES CXX)

set(PLOTS_PLOTLY ON)
get_filename_component(repository "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
add_subdirectory("${repository}" library)

add_custom_target(docs_plots)
file(GLOB sources CONFIGURE_DEPENDS "*.cpp")
foreach(source IN LISTS sources)
    get_filename_component(name "${source}" NAME_WE)
    add_executable(docs_${name} "${source}")
    target_link_libraries(docs_${name} PRIVATE plots_plotly)
    # The programs write to docs/plots, seen from the root of the repository.
    add_custom_target(draw_${name} COMMAND docs_${name} WORKING_DIRECTORY "${repository}" VERBATIM)
    add_dependencies(docs_plots draw_${name})
endforeach()
