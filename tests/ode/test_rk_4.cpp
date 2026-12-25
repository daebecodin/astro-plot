/** @file test_rk_4.cpp
 * @brief Check classical RK4 stages, convergence and recovery.
 */
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
    template<typename real>
    class RK4Test : public ::testing::Test
    {
        protected:
            ode::State<real> initial;
            ode::OdeRK4<real> solver{real{1}};

            void SetUp() override
            {
                initial.resize(1);
                initial.pos.x[0] = 1;
                solver.initialize(2, initial);
            }

            static void oscillator(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                const auto& [pos, vel] = state;
                auto& [drdt, dvdt] = out;
                drdt = vel;
                dvdt.set(0, {-pos.x[0], 0, 0});
            }

            void check_stage(int calls, real t, const ode::State<real>& state)
            {
                const real times[] = {2, 2.25, 2.25, 2.5};
                const real positions[] = {1, 1, 0.9375, 0.875};
                const real velocities[] = {0, -0.25, -0.25, -0.46875};
                ASSERT_LT(calls, 4);
                EXPECT_EQ(t, times[calls]);
                const auto& [pos, vel] = state;
                EXPECT_EQ(pos.x[0], positions[calls]);
                EXPECT_EQ(vel.x[0], velocities[calls]);
            }

            auto checked_stages(int& calls)
            {
                return [this, &calls](real t, const auto& state, auto& out)
                {
                    ASSERT_NO_FATAL_FAILURE(check_stage(calls++, t, state));
                    oscillator(t, state, out);
                };
            }

            void expect_before_retry()
            {
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                EXPECT_EQ(sol_pos.x[0], 1);
                EXPECT_EQ(sol_vel.x[0], 0);
                EXPECT_EQ(solver.get_t(), 2);
                EXPECT_EQ(solver.get_nstep(), 0u);
                EXPECT_EQ(solver.get_neval(), 3u);
            }

            void expect_after_retry()
            {
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                const auto tolerance = 4 * std::numeric_limits<real>::epsilon();
                EXPECT_NEAR(sol_pos.x[0], 13.0 / 24, tolerance);
                EXPECT_NEAR(sol_vel.x[0], -5.0 / 6, tolerance);
                EXPECT_EQ(solver.get_t(), 3);
                EXPECT_EQ(solver.get_nstep(), 1u);
                EXPECT_EQ(solver.get_neval(), 7u);
            }

            static void linear_acceleration(real t, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                ASSERT_EQ(out.size(), 2u);
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {0, 0, 0});
                dvdt.set(1, {0, 6 * t, -6 * t});
            }

            void expect_second_particle()
            {
                const auto& [pos, vel] = solver.get_sol();
                const auto& [pos_x, pos_y, pos_z] = pos;
                const auto& [vel_x, vel_y, vel_z] = vel;
                const auto tolerance = 8 * std::numeric_limits<real>::epsilon();
                EXPECT_NEAR(pos_y[1], 1, tolerance);
                EXPECT_NEAR(pos_z[1], -1, tolerance);
                EXPECT_NEAR(vel_y[1], 3, tolerance);
                EXPECT_NEAR(vel_z[1], -3, tolerance);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(RK4Test, Scalars);

    TYPED_TEST(RK4Test, ExactEndpointUsesShortenedStepForEveryStage)
    {
        int calls = 0;
        auto rhs = this->checked_stages(calls);
        this->solver.solve_fixed(rhs, TypeParam{0.5}, ode::EndpointPolicy::Exact);
        EXPECT_EQ(calls, 4);
        EXPECT_EQ(this->solver.get_t(), 2.5);
        EXPECT_EQ(this->solver.get_nstep(), 1u);
        EXPECT_EQ(this->solver.get_neval(), 4u);
    }

    TYPED_TEST(RK4Test, FailedFourthStageAllowsRetry)
    {
        auto rhs = [calls = 0](TypeParam t, const auto& state, auto& out) mutable
        {
            if (++calls == 4)
                throw std::runtime_error("Fourth stage failed");
            TestFixture::oscillator(t, state, out);
        };
        EXPECT_THROW(this->solver.step(rhs), std::runtime_error);
        this->expect_before_retry();

        this->solver.step(rhs);
        this->expect_after_retry();
    }

    TYPED_TEST(RK4Test, ResizesStagesAfterReset)
    {
        this->solver.step(this->oscillator);
        this->initial.resize(2);
        this->solver.reset(0, this->initial);
        this->solver.step(this->linear_acceleration);
        this->expect_second_particle();
    }

    TYPED_TEST(RK4Test, OscillatorConvergesAtFourthOrder)
    {
        const auto error = [&](std::size_t steps)
        {
            ode::OdeRK4<TypeParam> solver(TypeParam{1} / static_cast<TypeParam>(steps));
            solver.initialize(0, this->initial);
            solver.solve_steps(this->oscillator, steps);
            EXPECT_EQ(solver.get_neval(), 4 * steps);
            const auto& [pos, vel] = solver.get_sol();
            return std::hypot(pos.x[0] - std::cos(1.0), vel.x[0] + std::sin(1.0));
        };
        EXPECT_NEAR(error(4) / error(8), 16.0, 1.0);
    }
}
