# Keep numerical checks available when the optional renderer is disabled.
find_package(GTest REQUIRED)
include(GoogleTest)
add_executable(plots_tests
    test_config.cpp
    test_annotation.cpp
    test_plot.cpp
    test_data.cpp
    test_axes.cpp
    test_colors.cpp
    test_style.cpp
    test_primitives.cpp
    test_quiver.cpp
    test_stroke.cpp
    test_range_views.cpp
    test_flags.cpp
)
plots_use_short_includes(plots_tests)
target_link_libraries(plots_tests PRIVATE plots GTest::gtest_main)
if(PLOTS_GUI)
    target_sources(plots_tests PRIVATE test_render.cpp test_sdl.cpp)
    target_link_libraries(plots_tests PRIVATE plots_gui plots_backend)
    add_executable(plots_example example.cpp)
    plots_use_short_includes(plots_example)
    target_link_libraries(plots_example PRIVATE plots_gui)
endif()
if(PLOTS_PLOTLY)
    find_package(nlohmann_json CONFIG REQUIRED)
    target_sources(plots_tests PRIVATE test_plotly.cpp)
    target_link_libraries(plots_tests PRIVATE plots_plotly nlohmann_json::nlohmann_json)
endif()
if(PLOTS_GUI AND PLOTS_PLOTLY)
    target_sources(plots_tests PRIVATE test_backend.cpp)
endif()
gtest_discover_tests(plots_tests PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy")
