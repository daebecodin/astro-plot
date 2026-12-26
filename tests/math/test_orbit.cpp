#include "math/orbit.h"

#include <gtest/gtest.h>
#include <limits>
#include <numbers>

namespace
{
    using namespace astro::math::orbit;

    template<typename T>
    class OrbitTest : public ::testing::Test {};
    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OrbitTest, Scalars);

    TYPED_TEST(OrbitTest, ApsidesAndHillRadius)
    {
        using T = TypeParam;
        constexpr auto tolerance = 16 * std::numeric_limits<T>::epsilon();
        EXPECT_EQ(periapsis_distance(T{4}, T{0.5}), 2);
        EXPECT_EQ(apoapsis_distance(T{4}, T{0.5}), 6);
        EXPECT_EQ(periapsis_distance(T{-4}, T{1.5}), 2);
        EXPECT_NEAR(hill_radius(T{100}, T{3}, T{1000000}), 1, tolerance);
        EXPECT_EQ(hill_radius(T{1}, T{0}, T{1}), 0);
        EXPECT_THROW((void)periapsis_distance(T{4}, T{1}), std::domain_error);
        EXPECT_THROW((void)apoapsis_distance(T{-4}, T{1.5}), std::domain_error);
        EXPECT_THROW((void)hill_radius(T{1}, T{-1}, T{1}), std::domain_error);
        EXPECT_THROW((void)hill_radius(T{1}, T{1}, T{0}), std::domain_error);
    }

    TYPED_TEST(OrbitTest, EllipticAnomaliesPreserveQuadrants)
    {
        using T = TypeParam;
        constexpr auto pi = std::numbers::pi_v<T>;
        constexpr auto tolerance = 32 * std::numeric_limits<T>::epsilon();
        /* For e = 1/2, ν = 120 degrees corresponds to E = 90 degrees. */
        const T angle = 2 * pi / 3;
        EXPECT_NEAR(eccentric_anomaly(angle, T{0.5}), pi / 2, tolerance);
        EXPECT_NEAR(mean_anomaly(angle, T{0.5}), pi / 2 - T{0.5}, tolerance);
        EXPECT_NEAR(mean_anomaly(-angle, T{0.5}), 3 * pi / 2 + T{0.5}, tolerance);
        EXPECT_NEAR(mean_anomaly(angle, T{0}), angle, tolerance);
        EXPECT_THROW((void)eccentric_anomaly(angle, T{1}), std::domain_error);
        EXPECT_THROW((void)mean_anomaly(angle, T{-1}), std::domain_error);
        EXPECT_THROW((void)mean_anomaly(std::numeric_limits<T>::infinity(), T{0}),
                     std::domain_error);
    }
}
