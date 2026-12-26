#include "astro.h"

#include <gtest/gtest.h>

#include <array>
#include <numbers>
#include <string_view>

namespace
{
    using namespace astro;

    TEST(Presets, BinaryDefaultsAndCustomPeriod)
    {
        const auto pair = presets::binary();
        EXPECT_EQ(pair.units(), units::normalized());
        EXPECT_FALSE(pair.primary());
        const auto& [pos, vel] = pair.initial_state();
        EXPECT_EQ(pos.x[0], -0.5);
        EXPECT_EQ(pos.x[1], 0.5);
        EXPECT_EQ(vel.y[0], -0.5);
        EXPECT_EQ(vel.y[1], 0.5);

        const auto custom = presets::binary({"A", 6}, {"B", 2},
            {.orbital_period = 2 * std::numbers::pi});
        EXPECT_NEAR(custom.initial_state().pos.x[1], 1.5, 1e-14);
        const auto stars = presets::binary({"A", solar_masses(1)}, {"B", solar_masses(1)},
            {.semi_major_axis = au(2)}, units::si);
        EXPECT_DOUBLE_EQ(stars.initial_state().pos.x[1], constants::au);
    }

    TEST(Presets, PlanetarySystemsKeepTheirPrimary)
    {
        const auto check = [](const particle_batch& batch, std::string_view name, size_t count)
        {
            ASSERT_EQ(batch.size(), count);
            EXPECT_EQ(batch.primary(), batch.ids().front());
            EXPECT_EQ(batch.names().front(), name);
            EXPECT_EQ(batch.units(), units::astronomical);
        };
        check(presets::mercury_system(), "Mercury", 1);
        check(presets::venus_system(), "Venus", 1);
        check(presets::earth_system(), "Earth", 2);
        check(presets::mars_system(), "Mars", 3);
        check(presets::jupiter_system(), "Jupiter", 5);
        check(presets::saturn_system(), "Saturn", 8);
        check(presets::uranus_system(), "Uranus", 6);
        check(presets::neptune_system(), "Neptune", 3);
        check(presets::pluto_system(), "Pluto", 6);
    }

    TEST(Presets, SolarSystemOptionsCompose)
    {
        const auto basic = presets::solar_system();
        constexpr std::array names{"Sun", "Mercury", "Venus", "Earth", "Mars", "Jupiter",
                                   "Saturn", "Uranus", "Neptune"};
        EXPECT_TRUE(std::ranges::equal(basic.names(), names));
        EXPECT_EQ(presets::solar_system({.moons = true}).size(), 30u);
        EXPECT_EQ(presets::solar_system({.dwarf_planets = true}).size(), 14u);
        auto full = presets::solar_system({.moons = true, .dwarf_planets = true}, units::si);
        ASSERT_EQ(full.size(), 40u);
        EXPECT_EQ(full.primary(), full.ids().front());
        EXPECT_EQ(full.units(), units::si);
        EXPECT_THROW((void)presets::solar_system({}, units::normalized()), std::invalid_argument);

        auto system = make_system(full, {.shift_to_barycentric_frame = true});
        auto sim = make_simulation<fixed::leapfrog>(system, minutes(1));
        sim.step();
        EXPECT_EQ(sim.time(), 60);
    }

    TEST(Presets, EarthMoonMatchesJ2000HorizonsVectors)
    {
        constexpr unit_system scales{units::kilometer, units::kilogram, units::second};
        const auto earth = presets::earth_system(scales);
        const auto& [pos, vel] = earth.initial_state();
        /* Independent Horizons vectors in km and km/s, target 301 relative to 399. */
        EXPECT_NEAR(pos.x[1], -291608.384188, 1e-5);
        EXPECT_NEAR(pos.y[1], -274979.741673, 1e-5);
        EXPECT_NEAR(pos.z[1], 36271.196627, 1e-5);
        EXPECT_NEAR(vel.x[1], 0.643531389, 1e-8);
        EXPECT_NEAR(vel.y[1], -0.730983983, 1e-8);
        EXPECT_NEAR(vel.z[1], -0.011506465, 1e-8);

        particle_batch solar(scales, presets::bodies::sun);
        const auto ids = solar.add(earth, presets::orbits::earth);
        ASSERT_EQ(ids.size(), 2u);
        const auto& outer = solar.initial_state().pos;
        const auto fraction = earth.masses()[1] / (earth.masses()[0] + earth.masses()[1]);
        /* Target 3 relative to the Sun. The outer orbit belongs to the pair. */
        EXPECT_NEAR(outer.x[1] + fraction * pos.x[1], -26502576.889713, 1e-3);
        EXPECT_NEAR(outer.y[1] + fraction * pos.y[1], 144693955.627991, 1e-3);
        EXPECT_NEAR(outer.z[1] + fraction * pos.z[1], -170.433190, 1e-3);
    }
}
