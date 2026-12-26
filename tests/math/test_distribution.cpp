#include "math/distribution.h"

#include <gtest/gtest.h>
#include <random>

namespace
{
    using namespace astro;
    using namespace math::stats;

    template<typename real>
    class DistributionTest : public ::testing::Test {};

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(DistributionTest, Scalars);

    /** Replay the same draws through the deterministic overloads. */
    TYPED_TEST(DistributionTest, EngineAndSampleAgree)
    {
        using real = TypeParam;
        std::mt19937 engine{42};
        auto replay = engine;
        const real low = 1, high = 4;
        EXPECT_EQ(annulus_radius(low, high, engine),
                  annulus_radius(low, high, uniform_sample<real>(replay)));
        EXPECT_EQ(azimuth<real>(engine), azimuth(uniform_sample<real>(replay)));
        EXPECT_EQ(power_law_radius(low, high, engine),
                  power_law_radius(low, high, uniform_sample<real>(replay)));
        std::normal_distribution<real> normal;
        EXPECT_EQ(gaussian(low, high, engine), gaussian(low, high, normal(replay)));
        EXPECT_EQ(engine, replay);
    }

    TYPED_TEST(DistributionTest, InvalidParametersPreserveEngine)
    {
        using real = TypeParam;
        std::mt19937 engine{42};
        const auto initial = engine;
        EXPECT_THROW(annulus_radius(real{2}, real{1}, engine), std::invalid_argument);
        EXPECT_THROW(power_law_radius(real{0}, real{1}, engine), std::invalid_argument);
        EXPECT_THROW(gaussian(real{1}, real{0}, engine), std::invalid_argument);
        EXPECT_EQ(engine, initial);
    }
}
