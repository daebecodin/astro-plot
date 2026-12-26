#include "astro.h"

#include <gtest/gtest.h>

#include <limits>
#include <numbers>

namespace
{
    using namespace astro;

    template<typename T>
    class OrbitalTest : public ::testing::Test {};
    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OrbitalTest, Scalars);

    TYPED_TEST(OrbitalTest, ReorderedSubsetMatchesLiveAndFrameMeasurements)
    {
        using T = TypeParam;
        particle::particle_batch<T> bodies(units::normalized(2));
        bodies.add({"Other", 1, 0, {20, 0, 0}});
        const auto a = bodies.add({"A", 3, 0, {1, 2, 3}, {1, 1, 1}});
        const auto b = bodies.add({"B", 1, 0, {3, 2, 3}, {1, 3, 1}});
        nbody::simulation sim(nbody::make_system(bodies), ode::ode_rk4<T>(0.125));
        nbody::recorder<T> recorder({.particles = {b, a}, .velocities = true},
                                    {0.0625, 0.25, 0.375});
        const auto history = sim.record_steps(4, recorder);
        ASSERT_EQ(history.particle_count(), 2u);
        EXPECT_THROW((void)analysis::total_energy(history), std::invalid_argument);
        EXPECT_EQ(analysis::relative_position(history, 0, a, b).x, 2);
        EXPECT_EQ(analysis::relative_velocity(history, 0, b, a).y, -2);
        EXPECT_EQ(analysis::distance(history, 0, a, b), 2);
        EXPECT_EQ(analysis::relative_speed(history, 0, a, b), 2);
        EXPECT_EQ(analysis::specific_angular_momentum(history, 0, a, b).z, 4);
        EXPECT_EQ(analysis::specific_orbital_energy(history, 0, a, b), -2);
        EXPECT_EQ(analysis::radial_velocity(history, 0, a, b), 0);
        EXPECT_EQ(analysis::semi_major_axis(history, 0, a, b), 2);
        EXPECT_EQ(analysis::orbital_period(history, 0, a, b), 2 * std::numbers::pi_v<T>);

        const auto elements = analysis::orbital_elements(history, a, b);
        const auto compare = [&](auto quantity, auto field)
        {
            const auto series = quantity(history, a, b);
            ASSERT_EQ(series.values.size(), history.frame_count());
            for (std::size_t i = 0; i < history.frame_count(); ++i)
            {
                EXPECT_EQ(series.times[i], history.frame(i).time);
                EXPECT_EQ(series.values[i], quantity(history, i, a, b));
                EXPECT_EQ(series.values[i], elements.values[i].*field);
            }
            EXPECT_EQ(series.values.back(), quantity(sim, a, b));
        };
        using Elements = math::orbit::orbital_elements<T>;
        compare(analysis::eccentricity, &Elements::eccentricity);
        compare(analysis::semi_major_axis, &Elements::semi_major_axis);
        compare(analysis::orbital_period, &Elements::orbital_period);
        compare(analysis::inclination, &Elements::inclination);
        compare(analysis::longitude_of_ascending_node, &Elements::longitude_of_ascending_node);
        compare(analysis::argument_of_periapsis, &Elements::argument_of_periapsis);
        compare(analysis::true_anomaly, &Elements::true_anomaly);
    }

    TEST(Orbital, PositionOnlyAndMissingMetadata)
    {
        auto bodies = presets::binary();
        const auto a = bodies.ids()[0];
        const auto b = bodies.ids()[1];
        auto sim = make_simulation<fixed::leapfrog>(make_system(bodies), 0.01);
        const auto history = sim.record(0.02, {.particles = {b, a}});
        EXPECT_EQ(analysis::distance(history, a, b).values.front(), 1);
        EXPECT_EQ(analysis::relative_position(history, a, b).values.front().x, 1);
        EXPECT_THROW((void)analysis::eccentricity(history, a, b), std::invalid_argument);
        EXPECT_THROW((void)analysis::relative_speed(history, 0, a, b), std::invalid_argument);
        EXPECT_THROW((void)analysis::distance(history, a, a), std::invalid_argument);
        EXPECT_THROW((void)analysis::distance(sim, b, b), std::invalid_argument);
        EXPECT_THROW((void)analysis::distance(history, a, {9}), std::out_of_range);
        EXPECT_THROW((void)analysis::distance(history, 99, a, b), std::out_of_range);

        trajectory raw(sim.system().particles().ids(), true);
        EXPECT_TRUE(analysis::distance(raw, a, b).values.empty());
        raw.append(0, sim.state());
        EXPECT_EQ(analysis::relative_speed(raw, 0, a, b), analysis::relative_speed(sim, a, b));
        EXPECT_THROW((void)analysis::orbital_period(raw, a, b), std::invalid_argument);
    }

    TEST(Orbital, RecordOnlyEarthAndMoonFromSolarSystem)
    {
        particle_batch bodies(units::astronomical, presets::bodies::sun);
        const auto ids = bodies.add(presets::earth_system(), presets::orbits::earth);
        const auto earth = ids[0], moon = ids[1];
        auto sim = make_simulation<adaptive::gr15>(make_system(bodies), hours(1));
        const auto initial = analysis::orbital_elements(sim, earth, moon);
        const auto history = sim.record(days(1), {
            .save_interval = hours(6), .particles = {earth, moon}, .velocities = true
        });
        ASSERT_EQ(history.particle_count(), 2u);
        const auto series = analysis::eccentricity(history, earth, moon);
        ASSERT_EQ(series.values.size(), 5u);
        EXPECT_EQ(series.values.front(), initial.eccentricity);
        EXPECT_NEAR(series.values.back(), analysis::eccentricity(sim, earth, moon), 1e-12);
        EXPECT_THROW((void)analysis::distance(history, {0}, moon), std::out_of_range);
    }

    TEST(Orbital, InclinedOrbitAndUnboundPeriods)
    {
        particle_batch bodies(units::normalized());
        const auto a = bodies.set_primary({"Star", 2});
        const auto b = bodies.add({"Planet", 0}, {.semi_major_axis = 2, .eccentricity = 0.3,
            .inclination = 0.4, .longitude_of_ascending_node = 0.5,
            .argument_of_periapsis = 0.6, .true_anomaly = 5.0});
        const auto c = bodies.add({"Parabolic", 0, 0, {1, 0, 0}, {0, 2, 0}});
        const auto d = bodies.add({"Hyperbolic", 0, 0, {1, 0, 0}, {0, 3, 0}});
        auto sim = make_simulation<fixed::leapfrog>(make_system(bodies), 0.01);
        EXPECT_NEAR(analysis::inclination(sim, a, b), 0.4, 1e-14);
        EXPECT_NEAR(analysis::longitude_of_ascending_node(sim, a, b), 0.5, 1e-14);
        EXPECT_NEAR(analysis::argument_of_periapsis(sim, a, b), 0.6, 1e-14);
        EXPECT_NEAR(analysis::true_anomaly(sim, a, b), 5.0, 1e-14);
        EXPECT_FALSE(analysis::orbital_period(sim, a, c));
        EXPECT_FALSE(analysis::orbital_period(sim, a, d));
        EXPECT_EQ(analysis::semi_major_axis(sim, a, c), std::numeric_limits<double>::infinity());
        EXPECT_LT(analysis::semi_major_axis(sim, a, d), 0);
    }
}
