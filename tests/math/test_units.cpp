#include "astro.h"

#include <gtest/gtest.h>

namespace
{
    using namespace astro;

    constexpr auto solar = units::astronomical;
    static_assert(resolve<double>(2.0, units::normalized()) == 2.0);
    static_assert(resolve<double>(kilometers(2), units::si) == 2000.0);
    static_assert(years(1) == days(365.25));
    static_assert(hours(0.5) == minutes(30));
    static_assert(units::si.convert(years(1)) == 31'557'600);
    static_assert(solar.convert(days(1)) == 1.0 / 365.25);
    static_assert(units::galactic.convert(years(1e6)) == 1);
    static_assert(units::si.G() == math::grav::G);
    static_assert(solar.convert(149'597'870'700.0, units::meter) == 1);

    TEST(UnitsTest, NominalMassScales)
    {
        EXPECT_DOUBLE_EQ(solar.convert(1, units::earth_mass), 3.986004e14 / 1.3271244e20);
        EXPECT_DOUBLE_EQ(solar.convert(1, units::jupiter_mass), 1.2668653e17 / 1.3271244e20);
        EXPECT_NEAR(solar.G(), 39.4769264, 1e-6);
        constexpr unit_system earth{units::kilometer, units::earth_mass, units::second};
        EXPECT_DOUBLE_EQ(earth.G(), 398600.4);
        EXPECT_DOUBLE_EQ(earth.convert(1, units::au), 149597870.7);
    }

    TEST(UnitsTest, SameEarthInDifferentMassUnits)
    {
        const body_properties earth{.name = "Earth", .mass = earth_masses(1)};
        constexpr unit_system terrestrial{.mass = units::earth_mass};
        particle_batch kg(units::si, earth);
        particle_batch suns(units::astronomical, earth);
        particle_batch earths(terrestrial, earth);

        EXPECT_DOUBLE_EQ(kg.masses()[0], constants::earth_gm / constants::G);
        EXPECT_DOUBLE_EQ(suns.masses()[0], constants::earth_gm / constants::solar_gm);
        EXPECT_DOUBLE_EQ(earths.masses()[0], 1);
        EXPECT_DOUBLE_EQ(kg.masses()[0] * units::si.G(), earths.masses()[0] * terrestrial.G());
    }

    TEST(UnitsTest, GravityAndLabelsFollowBatch)
    {
        particle_batch bodies(solar);
        bodies.add({"Sun", 1});
        bodies.add({"Tracer", 0, 0, {1, 0, 0}, {0, 6, 0}});
        EXPECT_THROW((void)units::normalized(0), std::invalid_argument);
        EXPECT_EQ(bodies.size(), 2u);
        auto system = make_system(bodies, {.gravity = gravity_solver::barnes_hut});
        EXPECT_EQ(system->config().G, solar.G());

        simulation sim(system, fixed::leapfrog(solar.convert(days(1))));
        recorder capture;
        auto history = sim.record_steps(2, capture);
        const auto& settings = *history.metadata()->settings;
        EXPECT_EQ(settings.units, (nbody::unit_labels{"AU", "Msun", "yr"}));
        EXPECT_DOUBLE_EQ(settings.initial_dt, 1.0 / 365.25);

        recorder wrong({.units = {"m", "kg", "s"}});
        EXPECT_THROW((void)sim.record_steps(1, wrong), std::invalid_argument);
    }
}
