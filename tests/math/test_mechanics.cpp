#include "math/grav.h"
#include "math/mechanics.h"

#include <gtest/gtest.h>
#include <array>
#include <limits>

namespace
{
    using namespace astro;
    using namespace math::mech;
    using math::grav::gravitational_potential_energy;

    template<typename real>
    class MechanicsTest : public ::testing::Test
    {
        protected:
            std::array<real, 3> masses{1, 3, 0};
            vec3_soa<real> pos{{-3, 1, 1}, {0, 0, 0}, {0, 0, 0}};
            vec3_soa<real> vel{{2, 2, 90}, {-3, 1, 80}, {1, 1, 70}};
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(MechanicsTest, Scalars);

    TYPED_TEST(MechanicsTest, OwnedAndBorrowedFieldsMatchVectorSpans)
    {
        using real = TypeParam;
        const std::span<const real> masses(this->masses);
        const std::array<vec3<real>, 3> p{{{-3, 0, 0}, {1, 0, 0}, {1, 0, 0}}};
        const std::array<vec3<real>, 3> v{{{2, -3, 1}, {2, 1, 1}, {90, 80, 70}}};
        const std::span<const vec3<real>> positions(p), velocities(v);
        const auto check = [&](const auto& pos, const auto& vel)
        {
            EXPECT_EQ(kinetic_energy(masses, vel), 16);
            EXPECT_EQ(kinetic_energy(masses, vel), kinetic_energy(masses, velocities));
            EXPECT_EQ(linear_momentum(masses, vel).x, linear_momentum(masses, velocities).x);
            EXPECT_EQ(linear_momentum(masses, vel).z, 4);
            EXPECT_EQ(center_of_mass(masses, pos).x, center_of_mass(masses, positions).x);
            EXPECT_EQ(center_of_mass_velocity(masses, vel).z, 1);
            EXPECT_EQ(angular_momentum(masses, pos, vel).z, 12);
            EXPECT_EQ(angular_momentum(masses, pos, vel).z,
                      angular_momentum(masses, positions, velocities).z);
            EXPECT_EQ(gravitational_potential_energy(masses, pos, 0, 2), -1.5);
            EXPECT_EQ(gravitational_potential_energy(masses, pos, 3, 2),
                      gravitational_potential_energy(masses, positions, 3, 2));
        };
        check(this->pos, this->vel);
        check(this->pos.view(0, 3), this->vel.view(0, 3));
    }

    TYPED_TEST(MechanicsTest, CountsEveryMassivePairOnce)
    {
        using real = TypeParam;
        const std::array<real, 3> masses{1, 2, 3};
        vec2_soa<real> p{{0, 3, 0}, {0, 0, 4}};
        const vec2_soa<real> v{{0, 0, 0}, {0, 1, 0}};
        const std::array<vec2<real>, 3> data{{{0, 0}, {3, 0}, {0, 4}}};
        const auto expected = -2.0 * (2.0 / 3 + 3.0 / 4 + 6.0 / 5);
        EXPECT_NEAR(gravitational_potential_energy(masses, p, 0, 2), expected, 1e-6);
        EXPECT_NEAR(gravitational_potential_energy(std::span<const real>(masses),
                    std::span<const vec2<real>>(data), 0, 2), expected, 1e-6);
        EXPECT_NEAR(angular_momentum(masses, p, v), 4, 4 * std::numeric_limits<real>::epsilon());
        EXPECT_EQ(kinetic_energy(masses, v), 1);
    }

    TYPED_TEST(MechanicsTest, ChecksMassesDimensionsAndSingularities)
    {
        using real = TypeParam;
        auto& p = this->pos;
        auto& m = this->masses;
        m[2] = 1;
        EXPECT_THROW((void)gravitational_potential_energy(m, p), std::domain_error);
        EXPECT_LT(gravitational_potential_energy(m, p, 1), 0);
        EXPECT_THROW((void)gravitational_potential_energy(m, p, -1), std::invalid_argument);
        EXPECT_THROW((void)gravitational_potential_energy(m, p, 1, 0), std::invalid_argument);
        m[2] = std::numeric_limits<real>::infinity();
        EXPECT_THROW((void)gravitational_potential_energy(m, p), std::invalid_argument);
        m.fill(0);
        EXPECT_EQ(gravitational_potential_energy(m, p), 0);
        EXPECT_THROW((void)center_of_mass(m, p), std::domain_error);
        EXPECT_THROW((void)kinetic_energy(m, p.view(0, 2)), std::invalid_argument);
        p.z.pop_back();
        EXPECT_THROW((void)linear_momentum(m, p), std::invalid_argument);
        EXPECT_THROW((void)gravitational_potential_energy(m, p), std::invalid_argument);
    }
}
