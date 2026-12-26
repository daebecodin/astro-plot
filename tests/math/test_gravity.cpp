/* Check SI rounding and propagation of a configurable gravitational constant. */
#include "system/system_config.h"

#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

namespace
{
    using namespace astro;
    TEST(Gravity, TwoBodyParameterWidensBeforeAddingMasses)
    {
        using math::grav::gravitational_parameter;
        constexpr float mass = std::numeric_limits<float>::max();
        static_assert(gravitational_parameter(mass, mass, 0.5) == mass);
        EXPECT_THROW((void)gravitational_parameter(mass, mass, 1), std::invalid_argument);
    }

    TEST(Gravity, FloatKeepsSIConstantUntilMultiplication)
    {
        constexpr nbody::system_config<float> config{};
        static_assert(config.G == math::grav::G);
        constexpr float mass = 17.0f;
        constexpr float expected = static_cast<float>(math::grav::G * mass);
        static_assert(expected != static_cast<float>(math::grav::G) * mass);
        EXPECT_EQ(math::grav::gravitational_parameter(mass), expected);
        EXPECT_EQ(math::grav::gravitational_parameter(mass, config.G), expected);
        EXPECT_TRUE(valid_config(config));
    }

    TEST(Gravity, AccelerationRoundsAfterInverseSquare)
    {
        constexpr float m = 15.0f;
        constexpr float r = 5.0f;
        const float inv = astro::numeric::inv_square(r);
        const float expected = static_cast<float>(math::grav::G * m * inv);
        EXPECT_EQ(math::grav::accel_mag(m, r), expected);
        EXPECT_EQ(math::grav::accel_mag(m, vec2<float>{r, 0}), expected);
        EXPECT_EQ(math::grav::accel_mag(m, vec3<float>{r, 0, 0}), expected);
    }

    template<typename real>
    class GravityTest : public ::testing::Test
    {
        protected:
            using T = real;
            static constexpr nbody::system_config<T> config{.G = 2};
            static constexpr auto g = config.G;
            static constexpr T m = 8, r = 2, zero = 0;
            static constexpr vec2<T> d2{r, 0};
            static constexpr vec3<T> d3{r, 0, 0};

            void check_magnitude()
            {
                using namespace math::grav;
                static_assert(std::is_same_v<decltype(gravitational_parameter(m, g)), T>);
                EXPECT_EQ(gravitational_parameter(m, g), 16);
                EXPECT_EQ(gravitational_parameter(m, r, g), 20);
                EXPECT_EQ(gravitational_parameter(m, zero, g), gravitational_parameter(m, g));
                EXPECT_EQ(accel_mag(m, r, g), 4);
                EXPECT_EQ(accel_mag(m, d2, g), 4);
                EXPECT_EQ(accel_mag(m, d3, g), 4);
            }

            void check_softening()
            {
                using namespace math::grav;
                EXPECT_EQ(softened_accel(m, zero, zero, zero, r, zero, zero, zero, g).x, 4);
                EXPECT_EQ(softened_accel(m, vec2<T>{}, d2, zero, g).x, 4);
                EXPECT_EQ(softened_accel(m, vec3<T>{}, d3, zero, g).x, 4);
            }

            void check_energy()
            {
                using namespace math::grav;
                EXPECT_EQ(gravitational_potential_energy(m, m, r, g), -64);
                EXPECT_EQ(gravitational_potential_energy(m, m, d2, zero, g), -64);
                EXPECT_EQ(gravitational_potential_energy(m, m, d3, zero, g), -64);
                EXPECT_EQ(escape_velocity_squared(m, r, g), 16);
                EXPECT_EQ(escape_velocity_squared(m, d2, zero, g), 16);
                EXPECT_EQ(escape_velocity_squared(m, d3, zero, g), 16);
            }
    };

    using Scalars = ::testing::Types<float, double, long double>;
    TYPED_TEST_SUITE(GravityTest, Scalars);

    TYPED_TEST(GravityTest, CustomGravityReachesEveryOverload)
    {
        this->check_magnitude();
        this->check_softening();
        this->check_energy();
    }
}
