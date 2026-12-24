find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(ode_tests
    ode/test_ode_base.cpp
    ode/test_ode_fixed.cpp
)
target_link_libraries(ode_tests PRIVATE astro_plot GTest::gtest_main)
gtest_discover_tests(ode_tests)
