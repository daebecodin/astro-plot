/** @file test_euler_cromer.cpp
 * @brief Check the velocity-first update, derivative storage and oscillator dynamics.
 */
#include "ode/fixed/ode_euler_cromer.h"
#include "test_system.h"

#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>

namespace
{
    template<typename real>
    class EulerCromerTest : public ::testing::Test
    {
        protected:
            ode::OdeEulerCromer<real> solver{real{0.25}};
            ode::State<real> initial;

            void SetUp() override
            {
                initial.resize(1);
                initial.pos.x[0] = 1;
                solver.initialize(0, initial);
            }

            /// Unit-frequency oscillator starting at rest at x = 1.
            static void oscillator(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                const auto& [pos, vel] = state;
                auto& [drdt, dvdt] = out;
                drdt = vel;
                dvdt.set(0, {-pos.x[0], 0, 0});
            }

            static void time_acceleration(real t, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {t, 0, 0});
            }

            void expect_short_step()
            {
                const auto& [pos, vel] = solver.get_sol();
                EXPECT_EQ(vel.x[0], 3);
                EXPECT_EQ(pos.x[0], 1.75); // Forward Euler would give 1.5.
                EXPECT_EQ(solver.get_dt(), 0.5);
                EXPECT_EQ(solver.get_t(), 4.25);
                EXPECT_EQ(solver.get_neval(), 1u);
                EXPECT_EQ(solver.get_nstep(), 1u);
            }

            void expect_uniform_motion()
            {
                const auto& [pos, vel] = solver.get_sol();
                const auto& [pos_x, pos_y, pos_z] = pos;
                EXPECT_EQ(pos_x[0], 5);
                EXPECT_EQ(pos_y[0], -6);
                EXPECT_EQ(pos_z[0], 8);
                EXPECT_EQ(vel.y[0], -3);
            }

            static void pair_acceleration(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {4, 0, 0});
                dvdt.set(1, {-4, 8, 12});
            }

            void expect_pair_motion()
            {
                const auto& [pos, vel] = solver.get_sol();
                EXPECT_EQ(pos.x[0], 1.75);
                EXPECT_EQ(vel.x[1], -1);
                EXPECT_EQ(vel.y[1], 6);
                EXPECT_EQ(vel.z[1], 9);
                EXPECT_EQ(pos.x[1], -0.25);
                EXPECT_EQ(pos.y[1], 2.5);
                EXPECT_EQ(pos.z[1], 3.75);
            }

            void check_wrong_size(Vec3SoA<real>& target, Vec3SoA<real>& source)
            {
                source.resize(1);
                source.x[0] = 1;
                EXPECT_THROW(ode::add_scaled(target, source, real{1}), std::invalid_argument);
            }

            double error(std::size_t steps)
            {
                solver.reset(0, initial);
                solver.set_dt(real{1} / steps);
                solver.solve_steps(oscillator, steps);
                const auto& [pos, vel] = solver.get_sol();
                return std::hypot(pos.x[0] - std::cos(1.0), vel.x[0] + std::sin(1.0));
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(EulerCromerTest, Scalars);

    TYPED_TEST(EulerCromerTest, UsesUpdatedVelocityAndActualStepSize)
    {
        this->initial.vel.x[0] = 2;
        this->solver.reset(4, this->initial);
        this->solver.set_dt(0.5);
        this->solver.solve_fixed(this->time_acceleration, 0.25, ode::EndpointPolicy::Exact);
        this->expect_short_step();
    }

    TYPED_TEST(EulerCromerTest, ConstantVelocity)
    {
        this->initial.vel.set(0, {2, -3, 4});
        this->solver.reset(0, this->initial);
        const ode::testing::TestSystem<TypeParam> system;
        this->solver.solve_steps(system, 8);
        this->expect_uniform_motion();
    }

    TYPED_TEST(EulerCromerTest, MultipleParticlesAndAxes)
    {
        this->initial.resize(2);
        this->initial.vel.set(1, {1, 2, 3});
        this->solver.reset(0, this->initial);
        this->solver.solve_steps(this->pair_acceleration, 2);
        this->expect_pair_motion();
    }

    TYPED_TEST(EulerCromerTest, ReusesStageAndResizesAfterReset)
    {
        for (std::size_t n : {1u, 5u, 2u})
        {
            this->initial.resize(n);
            this->solver.reset(0, this->initial);
            ode::testing::CheckedStage<TypeParam> rhs{n};
            this->solver.solve_steps(rhs, 3);
            EXPECT_EQ(this->solver.get_neval(), 3u);
        }
    }

    TYPED_TEST(EulerCromerTest, VectorUpdateRejectsInvalidSizesBeforeWriting)
    {
        Vec3SoA<TypeParam> target, source;
        target.resize(2);
        this->check_wrong_size(target, source);
        source.resize(2);
        source.z.clear();
        EXPECT_THROW(ode::add_scaled(target, source, TypeParam{1}), std::invalid_argument);
        EXPECT_EQ(target.x[0], 0);
    }

    TYPED_TEST(EulerCromerTest, FirstOrderConvergence)
    {
        const double coarse = this->error(64);
        const double fine = this->error(128);
        EXPECT_NEAR(coarse / fine, 2, 0.05);
    }

    TYPED_TEST(EulerCromerTest, OscillatorEnergyRemainsBounded)
    {
        this->solver.set_dt(0.0625);
        for (int i = 0; i < 4096; ++i)
        {
            this->solver.step(this->oscillator);
            const auto& [pos, vel] = this->solver.get_sol();
            const TypeParam x = pos.x[0];
            const TypeParam v = vel.x[0];
            // Energy oscillates around 1/2 for this stable step size.
            ASSERT_NEAR((x*x + v*v) / 2, 0.5, 0.02);
        }
    }
}
