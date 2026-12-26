#include "astro.h"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

namespace
{
    using namespace astro;

    template<typename T>
    class InitializationTest : public ::testing::Test {};

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(InitializationTest, Scalars);

    TYPED_TEST(InitializationTest, CircularBinaryNeedsNoPrimary)
    {
        particle::particle_batch<TypeParam> bodies(units::normalized());
        const auto [a, b] = bodies.add_binary({"A", 0.5}, {"B", 0.5}, {.semi_major_axis = 1});
        EXPECT_FALSE(bodies.primary());
        EXPECT_EQ(a.value, 0u);
        EXPECT_EQ(b.value, 1u);
        const auto& [pos, vel] = bodies.initial_state();
        EXPECT_EQ(pos.x[0], -0.5);
        EXPECT_EQ(pos.x[1], 0.5);
        EXPECT_EQ(vel.y[0], -0.5);
        EXPECT_EQ(vel.y[1], 0.5);
    }

    TYPED_TEST(InitializationTest, InclinedEccentricBinaryPreservesPrimary)
    {
        using T = TypeParam;
        particle::particle_batch<T> bodies(units::astronomical);
        const auto primary = bodies.set_primary({"Existing", 2});
        const auto [a, b] = bodies.add_binary(
            {"A", solar_masses(3)}, {"B", solar_masses(1)},
            {.semi_major_axis = au(2), .eccentricity = T{0.5}, .inclination = T{0.5}});
        EXPECT_EQ(bodies.primary(), primary);
        const auto first = get_particle(bodies, a);
        const auto second = get_particle(bodies, b);
        EXPECT_EQ(first.position.x, -0.25);
        EXPECT_EQ(second.position.x, 0.75);
        EXPECT_GT(second.velocity.z, 0);
        const auto tolerance = 64 * std::numeric_limits<T>::epsilon();
        EXPECT_NEAR(3 * first.velocity.y + second.velocity.y, 0, tolerance);
        EXPECT_NEAR(3 * first.velocity.z + second.velocity.z, 0, tolerance);
        const auto speed = math::vec::distance(first.velocity, second.velocity);
        EXPECT_NEAR(speed, std::sqrt(6 * units::astronomical.G()), tolerance);
    }

    TYPED_TEST(InitializationTest, RollbackRestoresRetiredIdsAndPrimary)
    {
        using T = TypeParam;
        particle::particle_batch<T> bodies(units::normalized());
        const auto retired = bodies.add({"Old", 1});
        const auto primary = bodies.set_primary({"Star", 1});
        bodies.erase(retired);
        EXPECT_THROW(bodies.add_binary({"A", 1}, {"B", 1, -1}, {.semi_major_axis = 2}),
                     std::invalid_argument);
        const std::array input{particle::particle<T>{"A", 1}, particle::particle<T>{"B", -1}};
        EXPECT_THROW(bodies.add(input), std::invalid_argument);
        const std::vector<particle::orbital_body<T>> planets{
            {{"First", 1}, {.semi_major_axis = 1}},
            {{"Invalid", 1}, {.semi_major_axis = 0}}
        };
        EXPECT_THROW(bodies.add(planets), std::domain_error);
        ASSERT_EQ(bodies.size(), 1u);
        EXPECT_EQ(bodies.primary(), primary);
        EXPECT_EQ(bodies.slot_for(primary), 0u);
        EXPECT_THROW((void)bodies.slot_for(retired), std::out_of_range);
        EXPECT_EQ(bodies.add({"Next", 1}).value, 2u);
    }

    TEST(Initialization, CollectionsUseTheSameRelativeOrbit)
    {
        particle_batch bodies(units::astronomical);
        const std::array stars{body{"A", 1}, body{"B", 2, 0, {5, 0, 0}, {0, 1, 0}}};
        const auto ids = bodies.add(stars);
        const std::array properties{body_properties{"Inner", 0}, body_properties{"Outer", 0}};
        const std::array orbits{orbital_elements{.semi_major_axis = au(1)},
                                orbital_elements{.semi_major_axis = au(2)}};
        const std::vector<orbital_body> group{{properties[0], orbits[0]},
                                              {properties[1], orbits[1]}};
        EXPECT_THROW(bodies.add(group), std::invalid_argument);
        bodies.set_primary(ids[0]);
        const auto first = bodies.add(group);
        const auto second = bodies.add(ids[1], group);
        const auto separate = bodies.add(ids[1], properties, orbits);
        EXPECT_EQ(bodies.primary(), ids[0]);
        ASSERT_EQ(first.size(), 2u);
        ASSERT_EQ(second.size(), 2u);
        ASSERT_EQ(separate.size(), 2u);
        for (std::size_t i = 0; i < group.size(); ++i)
        {
            const auto a = get_particle(bodies, first[i]);
            const auto b = get_particle(bodies, second[i]);
            const auto c = get_particle(bodies, separate[i]);
            EXPECT_EQ(a.name, properties[i].name);
            EXPECT_EQ(b.position.x, a.position.x + 5);
            EXPECT_EQ(b.position.x, c.position.x);
            EXPECT_EQ(b.velocity.y, c.velocity.y);
        }
        EXPECT_THROW(bodies.add(ids[1], properties, std::span(orbits).first(1)),
                     std::invalid_argument);
        EXPECT_EQ(bodies.size(), 8u);
    }

    TYPED_TEST(InitializationTest, PlacesSubsystemAboutEitherPrimary)
    {
        using batch = particle::particle_batch<TypeParam>;
        batch moons(units::normalized());
        const auto planet = moons.add({"Planet", 3, 1, {10, 2, 0}, {0, 4, 0}});
        moons.add({"Moon", 1, 0, {14, 2, 0}, {0, 8, 0}});

        batch bodies(units::normalized(), {"First", 12});
        const auto second = bodies.add({"Second", 12, 0, {5, 0, 0}, {0, 2, 0}});
        const auto first_ids = bodies.add(moons, {.semi_major_axis = 16});
        const auto second_ids = bodies.add(second, moons, {.semi_major_axis = 16});
        ASSERT_EQ(first_ids.size(), 2u);
        ASSERT_EQ(second_ids.size(), 2u);

        /* The source center is x = 11, vy = 5. The outer circular speed is √(16/16). */
        const auto a = get_particle(bodies, first_ids[0]);
        const auto b = get_particle(bodies, first_ids[1]);
        EXPECT_EQ(a.name, "Planet");
        EXPECT_EQ(a.radius, 1);
        EXPECT_EQ(b.name, "Moon");
        EXPECT_EQ(a.position.x, 15);
        EXPECT_EQ(a.position.y, 0);
        EXPECT_EQ(b.position.x, 19);
        EXPECT_EQ(a.velocity.y, 0);
        EXPECT_EQ(b.velocity.y, 4);
        EXPECT_EQ(get_particle(bodies, second_ids[0]).position.x, 20);
        EXPECT_EQ(get_particle(bodies, second_ids[1]).velocity.y, 6);
        EXPECT_EQ(bodies.primary(), bodies.ids().front());
        EXPECT_EQ(moons.size(), 2u);
        EXPECT_EQ(get_particle(moons, planet).position.x, 10);
        EXPECT_EQ(get_particle(moons, planet).velocity.y, 4);
    }

    TEST(Initialization, RejectsInvalidSubsystemsWithoutIssuingIds)
    {
        particle_batch bodies(units::normalized());
        particle_batch group(units::normalized());
        particle_batch other(units::normalized(2), {"Other", 1});
        const orbital_elements orbit{.semi_major_axis = 4};
        EXPECT_THROW(bodies.add(group, orbit), std::invalid_argument);
        bodies.set_primary({"Star", 1});
        EXPECT_THROW(bodies.add(bodies, orbit), std::invalid_argument);
        EXPECT_THROW(bodies.add(other, orbit), std::invalid_argument);
        EXPECT_THROW(bodies.add(group, orbit), std::domain_error);
        group.add({"Tracer", 0});
        EXPECT_THROW(bodies.add(group, orbit), std::domain_error);
        EXPECT_EQ(bodies.size(), 1u);
        EXPECT_EQ(bodies.add({"Next", 1}).value, 1u);
    }

    TYPED_TEST(InitializationTest, PeriodUsesCombinedMassForBinaryAndSubsystem)
    {
        using T = TypeParam;
        const auto period = 2 * std::numbers::pi_v<T>;
        const auto tolerance = 64 * std::numeric_limits<T>::epsilon();
        particle::particle_batch<T> pair(units::normalized());
        const auto [a, b] = pair.add_binary({"A", 6}, {"B", 2}, {.orbital_period = period});
        const auto first = get_particle(pair, a);
        const auto second = get_particle(pair, b);
        EXPECT_NEAR(first.position.x, -0.5, tolerance);
        EXPECT_NEAR(second.position.x, 1.5, tolerance);
        EXPECT_NEAR(second.velocity.y - first.velocity.y, 2, tolerance);

        particle::particle_batch<T> group(units::normalized(), {"Star", 56});
        const auto ids = group.add(pair, {.orbital_period = period});
        EXPECT_NEAR(get_particle(group, ids[0]).position.x, 3.5, tolerance);
        EXPECT_NEAR(get_particle(group, ids[1]).position.x, 5.5, tolerance);
    }

    TEST(Initialization, PhysicalPeriodAndRecoveredElements)
    {
        particle_batch bodies(units::astronomical, {"Sun", 1});
        const auto id = bodies.add({"Probe", 0}, {.eccentricity = 0.25,
                                                 .orbital_period = days(365.25)});
        const auto probe = get_particle(bodies, id);
        const auto elements = math::orbit::cartesian_to_keplerian(
            probe.position, probe.velocity, units::astronomical.G());
        ASSERT_TRUE(elements.orbital_period);
        EXPECT_NEAR(*elements.orbital_period, 1, 1e-13);
        EXPECT_NEAR(elements.eccentricity, 0.25, 1e-13);
        const auto copy = bodies.add({"Copy", 0}, elements);
        EXPECT_NEAR(get_particle(bodies, copy).position.x, probe.position.x, 1e-13);
    }

    TEST(Initialization, InvalidPeriodsPreserveBatch)
    {
        particle_batch bodies(units::normalized(), {"Star", 1});
        const body_properties probe{"Probe", 0};
        EXPECT_THROW(bodies.add(probe, {.orbital_period = days(1)}), std::invalid_argument);
        EXPECT_THROW(bodies.add(probe, {.orbital_period = 0}), std::domain_error);
        EXPECT_THROW(bodies.add(probe, {.orbital_period = -1}), std::domain_error);
        EXPECT_THROW(bodies.add(probe, {.eccentricity = 1, .orbital_period = 1}),
                     std::domain_error);
        const std::array group{
            orbital_body{probe, {.orbital_period = 2}},
            orbital_body{probe, {.semi_major_axis = 1, .orbital_period = 2}}
        };
        EXPECT_THROW(bodies.add(group), std::invalid_argument);
        EXPECT_EQ(bodies.size(), 1u);
        EXPECT_EQ(bodies.add(probe, {.orbital_period = 2}).value, 1u);
    }

    TEST(Initialization, PlanarBarycentricPair)
    {
        constexpr auto pair = math::mech::barycentric_pair(vec2<double>{4, 8}, 3, 1);
        static_assert(pair.first.x == -1 && pair.second.y == 6);
        EXPECT_THROW((void)math::mech::barycentric_pair(vec2<double>{}, 0, 0), std::domain_error);
    }
}
