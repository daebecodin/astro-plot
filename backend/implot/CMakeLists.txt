# Build the SDL host separately from the numerical figure API.
find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(implot3d CONFIG REQUIRED)

# Conan ships the ImGui platform and renderer sources separately from its core library.
string(TOUPPER "${CMAKE_BUILD_TYPE}" config)
set(bindings "${imgui_PACKAGE_FOLDER_${config}}/res/bindings")
if(NOT EXISTS "${bindings}/imgui_impl_sdlrenderer3.cpp")
    message(FATAL_ERROR "Install conanfile.txt and select its Conan build type and toolchain")
endif()

add_library(plots_backend STATIC
    "${bindings}/imgui_impl_sdl3.cpp"
    "${bindings}/imgui_impl_sdlrenderer3.cpp")
target_include_directories(plots_backend PUBLIC "${bindings}")
target_link_libraries(plots_backend PUBLIC SDL3::SDL3 imgui::imgui implot::implot implot3d::implot3d)
target_compile_features(plots_backend PRIVATE cxx_std_17)

add_library(plots_gui STATIC
    render.cpp
    axes.cpp
    guides.cpp
    tooltip.cpp
    colorbar.cpp
    interface.cpp
    annotation.cpp
    stroke.cpp
    markers.cpp
    quiver.cpp
    capacity.cpp
    legend.cpp
    window.cpp
    sdl_renderer.cpp
)
plots_use_short_includes(plots_gui)
target_link_libraries(plots_gui PUBLIC plots PRIVATE plots_backend plots_plotly)
