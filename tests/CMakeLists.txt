find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(ode_tests
    ode/test_ode_base.cpp
    ode/test_ode_adaptive.cpp
    ode/test_ode_fixed.cpp
    ode/test_free_functions.cpp
    ode/test_euler.cpp
    ode/test_euler_cromer.cpp
    ode/test_leapfrog.cpp
    ode/test_rk_4.cpp
    ode/test_rkf_45.cpp
    ode/test_dopri_54.cpp
    ode/test_high_order.cpp
    ode/test_gr_15.cpp
    ode/test_adams_bashforth.cpp
    ode/test_whfast.cpp
    math/test_distribution.cpp
    math/test_gravity.cpp
    math/test_units.cpp
    math/test_mechanics.cpp
    analysis/test_conservation.cpp
    analysis/test_measurements.cpp
    analysis/test_orbital.cpp
    math/test_vec3_soa.cpp
    math/test_orbit.cpp
    math/test_orbital_drift.cpp
    particle/test_particle_batch.cpp
    particle/test_initialization.cpp
    presets/test_presets.cpp
    system/test_direct_gravity.cpp
    system/test_barnes_hut.cpp
    system/test_system.cpp
    simulation/test_simulation.cpp
    simulation/test_api.cpp
    simulation/test_recorder.cpp
    simulation/test_trajectory.cpp
)
target_link_libraries(ode_tests PRIVATE astro GTest::gtest_main)
gtest_discover_tests(ode_tests)

if(ASTRO_HDF5)
    add_executable(hdf5_tests
        io/test_highfive.cpp
        io/test_hdf5_writer.cpp
        io/test_hdf5_reader.cpp
    )
    target_link_libraries(hdf5_tests PRIVATE astro_hdf5 GTest::gtest_main)
    gtest_discover_tests(hdf5_tests)
endif()
