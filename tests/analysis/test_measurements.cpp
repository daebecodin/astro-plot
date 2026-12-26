#include "analysis/measurements.h"
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <functional>

namespace
{
    using namespace astro;
    template<math::floating_point real>
    class MeasurementTest : public ::testing::Test
    {
        protected:
            auto simulation(bool coincident = false)
            {
                particle::particle_batch<real> bodies(units::normalized());
                const real x = coincident ? 0 : 2;
                bodies.add({"A", 1, 0, {}, {0, -1, 0}});
                bodies.add({"B", 3, 0, {x, 0, 0}, {0, 1, 0}});
                return nbody::simulation(nbody::make_system(bodies),
                                         ode::ode_rk4<real>(0.125));
            }

            static void check(real actual, real expected) { EXPECT_EQ(actual, expected); }
            static void check(vec3<real> actual, vec3<real> expected)
            {
                EXPECT_EQ(actual.x, expected.x);
                EXPECT_EQ(actual.y, expected.y);
                EXPECT_EQ(actual.z, expected.z);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(MeasurementTest, Scalars);

    TYPED_TEST(MeasurementTest, IndividualQuantitiesMatchSnapshotsAndRecordedTimes)
    {
        using real = TypeParam;
        auto sim = this->simulation();
        nbody::recorder<real> recorder({.particles = {{1}, {0}}, .velocities = true},
                                       {0.0625, 0.25, 0.375});
        const auto history = sim.record_steps(4, recorder);
        const auto live = analysis::measure(sim);
        const auto compare = [&](auto quantity, auto field)
        {
            this->check(quantity(sim), std::invoke(field, live));
            const auto series = quantity(history);
            ASSERT_EQ(series.times.size(), history.frame_count());
            ASSERT_EQ(series.values.size(), history.frame_count());
            for (std::size_t i = 0; i < history.frame_count(); ++i)
            {
                const auto expected = std::invoke(field, analysis::measure(history, i));
                EXPECT_EQ(series.times[i], history.frame(i).time);
                this->check(quantity(history, i), expected);
                this->check(series.values[i], expected);
            }
        };
        using Snapshot = analysis::measurements<real>;
        compare(analysis::kinetic_energy, &Snapshot::kinetic);
        compare(analysis::potential_energy, &Snapshot::potential);
        compare(analysis::total_energy, &Snapshot::energy);
        compare(analysis::linear_momentum, &Snapshot::momentum);
        compare(analysis::angular_momentum, &Snapshot::angular_momentum);
        compare(analysis::center_of_mass, &Snapshot::center);
        compare(analysis::center_of_mass_velocity, &Snapshot::center_velocity);
    }

    TYPED_TEST(MeasurementTest, PositionOnlyRecordingSupportsPotentialAndCenter)
    {
        auto sim = this->simulation();
        nbody::recorder<TypeParam> recorder;
        const auto history = sim.record_steps(1, recorder);
        EXPECT_EQ(analysis::potential_energy(history).values.front(), -1.5);
        EXPECT_EQ(analysis::center_of_mass(history, 0).x, 1.5);
        EXPECT_THROW((void)analysis::linear_momentum(history), std::invalid_argument);
        EXPECT_THROW((void)analysis::total_energy(history, 0), std::invalid_argument);
        EXPECT_THROW((void)analysis::kinetic_energy(history), std::invalid_argument);
        EXPECT_THROW((void)analysis::angular_momentum(history), std::invalid_argument);
        EXPECT_THROW((void)analysis::center_of_mass_velocity(history), std::invalid_argument);
        EXPECT_THROW((void)analysis::center_of_mass(history, 2), std::out_of_range);
    }

    TYPED_TEST(MeasurementTest, KineticEnergyAndMomentumSkipSingularPotential)
    {
        auto sim = this->simulation(true);
        nbody::recorder<TypeParam> recorder({.velocities = true});
        const auto history = sim.record_steps(0, recorder);
        EXPECT_THROW((void)analysis::potential_energy(history), std::domain_error);
        EXPECT_EQ(analysis::linear_momentum(history).values.at(0).y, 2);
        EXPECT_EQ(analysis::kinetic_energy(history, 0), 2);
        EXPECT_EQ(analysis::kinetic_energy(sim), 2);
    }

    TYPED_TEST(MeasurementTest, EmptySeriesAndMissingMetadata)
    {
        auto sim = this->simulation();
        nbody::trajectory<TypeParam> history(sim.system().particles().ids(), true);
        const auto empty = analysis::total_energy(history);
        EXPECT_TRUE(empty.times.empty());
        EXPECT_TRUE(empty.values.empty());
        history.append(0, sim.state());
        EXPECT_THROW((void)analysis::total_energy(history), std::invalid_argument);
        nbody::recorder<TypeParam> subset({.particles = {{0}}});
        EXPECT_THROW((void)analysis::center_of_mass(sim.record_steps(0, subset)),
                     std::invalid_argument);
    }

    TYPED_TEST(MeasurementTest, SeriesOwnsResultsAcrossChunkBoundaries)
    {
        using real = TypeParam;
        particle::particle_batch<real> bodies;
        bodies.add({"A", 2, 0, {}, {1, 0, 0}});
        nbody::simulation sim(nbody::make_system(bodies), ode::ode_euler<real>(0.25));
        nbody::recorder<real> recorder;
        auto centers = analysis::center_of_mass(sim.record_steps(4097, recorder));
        static_assert(std::same_as<decltype(centers), analysis::time_series<real, vec3<real>>>);
        ASSERT_EQ(centers.values.size(), 4098u);
        EXPECT_EQ(centers.times[4096], 1024);
        EXPECT_EQ(centers.values[4097].x, 1024.25);
    }
}
