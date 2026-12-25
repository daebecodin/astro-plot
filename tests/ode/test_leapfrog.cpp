/** @file test_leapfrog.cpp
 * @brief Validate Leapfrog staging, recovery, convergence and orbital invariants.
 */
#include "ode/fixed/ode_leapfrog.h"
#include "test_system.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace
{
    /** @brief Circular binary with G = 1, equal masses of 1/2 and unit separation. */
    template<typename real>
    class LeapfrogTest : public ::testing::Test
    {
        protected:
            ode::State<real> initial;
            ode::OdeLeapfrog<real> solver{real{0.25}};

            void SetUp() override
            {
                initial.resize(2);
                auto& [initial_pos, initial_vel] = initial;
                initial_pos.x = {-0.5, 0.5};
                initial_vel.y = {-0.5, 0.5};
                solver.initialize(0, initial);
            }

            static void binary(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                const auto& [pos, vel] = state;
                const real x = pos.x[1] - pos.x[0];
                const real y = pos.y[1] - pos.y[0];
                const real factor = binary_factor(x, y);
                auto& [drdt, dvdt] = out;
                drdt = vel;
                dvdt.set(0, {factor * x, factor * y, 0});
                dvdt.set(1, {-factor * x, -factor * y, 0});
            }

            static real binary_factor(real x, real y)
            {
                const real r = std::hypot(x, y);
                return real{0.5} / (r * r * r);
            }

            static void constant_acceleration(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {4, -8, 2});
            }

            void expect_accelerated_state()
            {
                const auto& [pos, vel] = solver.get_sol();
                EXPECT_EQ(pos.x[0], 1.625);
                EXPECT_EQ(pos.y[0], -0.5);
                EXPECT_EQ(pos.z[0], 0.3125);
                EXPECT_EQ(vel.x[0], 3);
                EXPECT_EQ(vel.y[0], -3);
                EXPECT_EQ(vel.z[0], 1.5);
            }

            static void check_endpoint(int calls, real t, const ode::State<real>& state)
            {
                EXPECT_EQ(t, calls == 0 ? 2.0 : 2.125);
                if (calls == 1)
                {
                    const auto& [pos, vel] = state;
                    EXPECT_EQ(vel.x[0], 0.125);
                    EXPECT_EQ(pos.x[0], -0.484375);
                }
            }

            static auto endpoint_acceleration(int& calls)
            {
                return [&calls](real t, const auto& state, auto& out)
                {
                    check_endpoint(calls++, t, state);
                    auto& [drdt, dvdt] = out;
                    drdt = state.vel;
                    dvdt.set(0, {t, 0, 0});
                    dvdt.set(1, {0, 0, 0});
                };
            }

            void fail_second_evaluation()
            {
                const auto fail = [](real t, const auto& state, auto& out)
                {
                    if (t > 0)
                        throw std::runtime_error("Endpoint evaluation failed");
                    binary(t, state, out);
                };
                EXPECT_THROW(solver.step(fail), std::runtime_error);
            }

            void expect_unmodified_state()
            {
                EXPECT_EQ(solver.get_t(), 0);
                EXPECT_EQ(solver.get_nstep(), 0u);
                EXPECT_EQ(solver.get_neval(), 1u);
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                const auto& [initial_pos, initial_vel] = initial;
                EXPECT_EQ(sol_pos.x, initial_pos.x);
                EXPECT_EQ(sol_vel.x, initial_vel.x);
            }

            double orbit_error(int steps)
            {
                solver.reset(0, initial);
                solver.set_dt(real{1} / steps);
                solver.solve_steps(binary, steps);
                const auto& [pos_x, pos_y, pos_z] = solver.get_sol().pos;
                return std::hypot(pos_x[1] - 0.5 * std::cos(1.0), pos_y[1] - 0.5 * std::sin(1.0));
            }

            void check_invariants(double roundoff)
            {
                const auto& [pos, vel] = solver.get_sol();
                const double x = pos.x[1] - pos.x[0];
                const double y = pos.y[1] - pos.y[0];
                const double vx = vel.x[1] - vel.x[0];
                const double vy = vel.y[1] - vel.y[0];
                // Relative orbit per unit reduced mass has energy -1/2 and angular momentum 1.
                const double energy = 0.5 * (vx * vx + vy * vy) - 1 / std::hypot(x, y);
                ASSERT_NEAR(energy, -0.5, 1e-7 + roundoff);
                ASSERT_NEAR(x * vy - y * vx, 1.0, roundoff);
            }

            void reverse_orbit()
            {
                auto reversed = solver.get_sol();
                auto& [vx, vy, vz] = reversed.vel;
                for (std::size_t i = 0; i < reversed.size(); ++i)
                {
                    vx[i] *= -1;
                    vy[i] *= -1;
                }
                solver.reset(0, reversed);
            }

            void expect_reversed_orbit()
            {
                constexpr auto tolerance = 128 * std::numeric_limits<real>::epsilon();
                const auto& [pos, vel] = solver.get_sol();
                for (std::size_t i = 0; i < pos.size(); ++i)
                {
                    EXPECT_NEAR(pos.x[i], initial.pos.x[i], tolerance);
                    EXPECT_NEAR(pos.y[i], initial.pos.y[i], tolerance);
                    EXPECT_NEAR(vel.x[i], -initial.vel.x[i], tolerance);
                    EXPECT_NEAR(vel.y[i], -initial.vel.y[i], tolerance);
                }
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(LeapfrogTest, Scalars);

    TYPED_TEST(LeapfrogTest, ConstantAccelerationIsExactOnAllAxes)
    {
        this->initial.resize(1);
        auto& [initial_pos, initial_vel] = this->initial;
        initial_pos.set(0, {1, 0, 0});
        initial_vel.set(0, {2, -1, 1});
        this->solver.reset(0, this->initial);
        this->solver.step(this->constant_acceleration);
        this->expect_accelerated_state();
        EXPECT_EQ(this->solver.get_neval(), 2u);
    }

    TYPED_TEST(LeapfrogTest, FractionalStepEvaluatesAtBothEndpoints)
    {
        this->solver.reset(2, this->initial);
        int calls = 0;
        auto rhs = this->endpoint_acceleration(calls);
        this->solver.solve_fixed(rhs, 0.125, ode::EndpointPolicy::Exact);
        EXPECT_EQ(calls, 2);
        EXPECT_EQ(this->solver.get_sol().vel.x[0], 0.2578125);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
        EXPECT_EQ(this->solver.get_t(), 2.125);
    }

    TYPED_TEST(LeapfrogTest, FailedSecondEvaluationAllowsRetryFromOriginalState)
    {
        this->fail_second_evaluation();
        this->expect_unmodified_state();
        this->solver.step(this->binary);
        EXPECT_EQ(this->solver.get_sol().pos.x[0], -0.484375);
        EXPECT_EQ(this->solver.get_neval(), 3u);
    }

    TYPED_TEST(LeapfrogTest, ReusesOneStageAcrossKicksAndResizesOnReset)
    {
        for (const std::size_t n : {1u, 5u, 2u})
        {
            this->initial.resize(n);
            this->solver.reset(0, this->initial);
            ode::testing::CheckedStage<TypeParam> rhs{n};
            this->solver.solve_steps(rhs, 3);
            EXPECT_EQ(this->solver.get_neval(), 6u);
            EXPECT_EQ(this->solver.get_sol().pos.y[0], -0.375);
        }
    }

    TYPED_TEST(LeapfrogTest, CircularOrbitConvergesAtSecondOrder)
    {
        const double coarse = this->orbit_error(16);
        const double fine = this->orbit_error(32);
        EXPECT_NEAR(coarse / fine, 4, 0.1);
    }

    TYPED_TEST(LeapfrogTest, TenOrbitsPreserveAngularMomentumAndBoundEnergyError)
    {
        constexpr int steps = 256;
        this->solver.set_dt(2 * std::numbers::pi_v<TypeParam> / steps);
        constexpr double roundoff = 128 * std::numeric_limits<TypeParam>::epsilon();
        for (int i = 0; i < 10 * steps; ++i)
        {
            this->solver.step(this->binary);
            ASSERT_NO_FATAL_FAILURE(this->check_invariants(roundoff));
        }
        EXPECT_EQ(this->solver.get_neval(), 20u * steps);
    }

    TYPED_TEST(LeapfrogTest, ReversingVelocitiesRetracesTheOrbit)
    {
        this->solver.set_dt(2 * std::numbers::pi_v<TypeParam> / 256);
        this->solver.solve_steps(this->binary, 73);
        this->reverse_orbit();
        this->solver.solve_steps(this->binary, 73);
        this->expect_reversed_orbit();
    }
}
