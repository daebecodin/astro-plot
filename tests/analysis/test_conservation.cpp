#include "analysis/conservation.h"
#include "ode/ode.h"

#include <gtest/gtest.h>

namespace
{
    using namespace astro;
    template<typename real>
    class ConservationTest : public ::testing::Test
    {
        protected:
            auto simulation()
            {
                particle::particle_batch<real> bodies(units::normalized());
                bodies.add({"A", 1, 0, {-1, 0, 0}, {2, -0.5, 0}});
                bodies.add({"B", 1, 0, {1, 0, 0}, {2, 0.5, 0}});
                return nbody::simulation(nbody::make_system(bodies),
                                         ode::ode_rk4<real>(0.015625));
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(ConservationTest, Scalars);

    TYPED_TEST(ConservationTest, MovingBinaryMatchesReorderedHistory)
    {
        using real = TypeParam;
        auto sim = this->simulation();
        const auto initial = analysis::measure(sim);
        EXPECT_EQ(initial.energy(), 3.75);
        EXPECT_EQ(initial.angular_momentum.z, 1);
        nbody::recorder<real> recorder({.particles = {{1}, {0}}, .velocities = true});
        const auto history = sim.record_steps(64, recorder);
        const auto current = analysis::measure(sim);
        const auto last = analysis::measure(history, 64);
        EXPECT_EQ(current.energy(), last.energy());
        EXPECT_NEAR(current.center.x, 2, 1e-5);
        const auto drift = analysis::conservation(initial, current);
        const auto series = analysis::conservation(history);
        ASSERT_EQ(series.size(), 65u);
        EXPECT_EQ(series.front().energy_error, 0);
        EXPECT_EQ(series.back().time, sim.time());
        EXPECT_EQ(series.back().energy_error, drift.energy_error);
        ASSERT_TRUE(drift.relative_energy_error);
        EXPECT_LT(*drift.relative_energy_error, 1e-5);
        EXPECT_LT(drift.angular_momentum_drift, 1e-5);
        EXPECT_LT(drift.momentum_drift, 1e-5);
        EXPECT_LT(drift.center_of_mass_drift, 1e-5);
    }

    TYPED_TEST(ConservationTest, ZeroBaselineStillReportsAbsoluteErrors)
    {
        analysis::measurements<TypeParam> initial{};
        auto current = initial;
        current.kinetic = 3;
        current.momentum = {3, 4, 0};
        current.angular_momentum = {0, 0, -2};
        current.center = {0, 1, 0};
        const auto drift = analysis::conservation(initial, current);
        EXPECT_FALSE(drift.relative_energy_error);
        EXPECT_EQ(drift.energy_error, 3);
        EXPECT_EQ(drift.momentum_drift, 5);
        EXPECT_EQ(drift.angular_momentum_drift, 2);
        EXPECT_EQ(drift.center_of_mass_drift, 1);
    }

    TYPED_TEST(ConservationTest, RejectsMissingVelocitiesAndIncompleteSelections)
    {
        auto sim = this->simulation();
        nbody::recorder<TypeParam> positions;
        nbody::recorder<TypeParam> subset({.particles = {{0}}, .velocities = true});
        auto history = sim.record_steps(1, positions);
        EXPECT_THROW((void)analysis::conservation(history), std::invalid_argument);
        history = sim.record_steps(1, subset);
        EXPECT_THROW((void)analysis::measure(history, 0), std::invalid_argument);
    }
}
