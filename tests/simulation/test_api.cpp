#include "astro.h"

#include <gtest/gtest.h>

namespace
{
    using namespace astro;

    TEST(Api, OrbitalHierarchy)
    {
        particle_batch bodies(units::normalized(2));
        const body_properties moon{"Moon", 0};
        EXPECT_THROW(bodies.add(moon, {.semi_major_axis = 1}), std::invalid_argument);
        body star{"Star", 3, 0, {2, 3, 4}, {1, 2, 3}};
        const auto sun = bodies.set_primary(star);
        const auto planet = bodies.add({"Planet", 1}, {.semi_major_axis = 2});
        const auto satellite = bodies.add(planet, moon, {.semi_major_axis = 0.5});
        EXPECT_EQ(bodies.primary(), sun);
        EXPECT_EQ(bodies.size(), 3u);
        EXPECT_DOUBLE_EQ(get_particle(bodies, satellite).position.x, 4.5);
        EXPECT_DOUBLE_EQ(get_particle(bodies, satellite).velocity.y, 6);
        EXPECT_THROW(bodies.set_primary(satellite), std::invalid_argument);
        bodies.set_primary(planet);
        EXPECT_EQ(bodies.size(), 3u);
        bodies.shift_to_barycentric_frame();
        const auto& [pos, vel] = bodies.initial_state();
        EXPECT_DOUBLE_EQ(math::mech::center_of_mass(bodies.masses(), pos).x, 0);
        EXPECT_DOUBLE_EQ(math::mech::center_of_mass_velocity(bodies.masses(), vel).y, 0);
        EXPECT_DOUBLE_EQ(pos.x[1] - pos.x[0], 2);
        bodies.erase(planet);
        EXPECT_FALSE(bodies.primary());
    }

    TEST(Api, BarycentricShiftIsOptionalAndPreservesRelativeMotion)
    {
        particle_batch bodies(units::normalized(2));
        bodies.add({"A", 3, 0, {2, 0, 0}, {0, 4, 0}});
        bodies.add({"B", 1, 0, {6, 0, 0}, {0, 8, 0}});
        auto original = bodies;
        const auto unchanged = make_system(original);
        EXPECT_EQ(unchanged->initial_state().pos.x[0], 2);
        EXPECT_EQ(unchanged->initial_state().vel.y[0], 4);

        const auto shifted = make_system(bodies, {
            .softening = 0.125,
            .gravity = gravity_solver::barnes_hut,
            .opening_angle = 0.25,
            .shift_to_barycentric_frame = true
        });
        const auto& [pos, vel] = shifted->initial_state();
        EXPECT_EQ(pos.x[0], -1);
        EXPECT_EQ(pos.x[1], 3);
        EXPECT_EQ(vel.y[0], -1);
        EXPECT_EQ(vel.y[1], 3);
        const auto& config = shifted->config();
        EXPECT_EQ(config.G, 2);
        EXPECT_EQ(config.softening, 0.125);
        EXPECT_EQ(config.gravity, gravity_solver::barnes_hut);
        EXPECT_EQ(config.opening_angle, 0.25);
    }

    TEST(Api, UndefinedBarycenterPreservesBatch)
    {
        particle_batch bodies;
        bodies.add({"Tracer", 0, 0, {1, 2, 3}, {4, 5, 6}});
        EXPECT_THROW((void)make_system(bodies, {.shift_to_barycentric_frame = true}),
                     std::domain_error);
        ASSERT_EQ(bodies.size(), 1u);
        EXPECT_EQ(bodies.initial_state().pos.x[0], 1);
        EXPECT_EQ(bodies.initial_state().vel.z[0], 6);
        EXPECT_NO_THROW((void)make_system(bodies));
    }

    TEST(Api, DurationAndRecording)
    {
        particle_batch bodies(units::astronomical, {.name = "Sun", .mass = 1});
        bodies.add({.name = "Earth", .mass = earth_masses(1)}, {.semi_major_axis = au(1)});
        auto source = make_system(bodies);
        auto sim = make_simulation<fixed::leapfrog>(source, hours(12));
        auto history = sim.record(days(3), {.save_interval = days(1), .velocities = true});
        ASSERT_EQ(history.frame_count(), 4u);
        EXPECT_DOUBLE_EQ(history.frame(1).time, 1.0 / 365.25);
        EXPECT_DOUBLE_EQ(*history.metadata()->settings->save_interval, 1.0 / 365.25);
        sim.reset();
        auto times = sim.record(days(3), {.save_times = {hours(1), days(2)},
                                         .initial = false, .final = false});
        ASSERT_EQ(times.frame_count(), 2u);
        EXPECT_DOUBLE_EQ(times.frame(0).time, 1.0 / (365.25 * 24));
        sim.reset();
        sim.step(hours(6));
        sim.solve(hours(6), ode::endpoint_policy::exact);
        EXPECT_DOUBLE_EQ(sim.time(), 0.5 / 365.25);
        EXPECT_EQ(sim.record_steps(4, {.save_every = 2}).frame_count(), 3u);
        EXPECT_EQ(sim.record_steps(2).frame_count(), 3u);
        EXPECT_THROW((void)sim.record(days(2), {.save_interval = days(1),
                                               .save_times = {days(1)}}), std::invalid_argument);
    }

    TEST(Api, CustomUnitsAndSolverFamilies)
    {
        constexpr unit_system scales{units::kilometer, units::earth_mass, units::day};
        static_assert(scales.convert(hours(12)) == 0.5);
        static_assert(scales == unit_system{units::kilometer, units::earth_mass, units::day});
        particle_batch bodies(scales);
        bodies.set_primary({"Earth", earth_masses(1), kilometers(6371)});
        math::orbit::orbital_elements<double> orbit{.semi_major_axis = 7000};
        bodies.add({"Probe", 0}, orbit);
        EXPECT_DOUBLE_EQ(bodies.radii()[0], 6371);
        EXPECT_DOUBLE_EQ(bodies.initial_state().pos.x[1], 7000);
        const auto source = make_system(bodies);
        auto first = make_simulation<adaptive::dopri54>(source, seconds(1));
        auto second = make_simulation<adaptive::gr15>(source, seconds(1));
        first.solve(minutes(1));
        second.solve(minutes(1));
        EXPECT_NEAR(first.time(), second.time(), 1e-14);
    }

    TEST(Api, NormalizedUsesNumericTimesOnly)
    {
        particle_batch bodies(units::normalized(2.5));
        bodies.set_primary({.name = "Star", .mass = 1});
        EXPECT_THROW(bodies.add({"Test", 0}, {.semi_major_axis = au(1)}), std::invalid_argument);
        auto source = make_system(bodies);
        EXPECT_EQ(source->config().G, 2.5);
        EXPECT_THROW(make_simulation<adaptive::gr15>(source, days(1)), std::invalid_argument);
        auto sim = make_simulation<fixed::rk4>(source, 0.01);
        EXPECT_THROW((void)sim.record(1, {.save_interval = days(1)}), std::invalid_argument);
        EXPECT_EQ(sim.record(0.02).frame_count(), 3u);
    }
}
