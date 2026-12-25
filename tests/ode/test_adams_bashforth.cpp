/** @file test_adams_bashforth.cpp
 * @brief Check AB4 startup, history, restart and fourth-order accuracy.
 */
#include "ode/fixed/ode_adams_bashforth.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
    template<typename real>
    class AdamsBashforthTest : public ::testing::Test
    {
        protected:
            ode::State<real> initial;
            ode::OdeAdamsBashforth<real> solver{real{0.25}};

            void SetUp() override
            {
                initial.resize(1);
                initial.pos.x[0] = 1;
                solver.initialize(0, initial);
            }

            static void oscillator(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                const auto& [pos, vel] = state;
                auto& [drdt, dvdt] = out;
                drdt = vel;
                for (std::size_t i = 0; i < state.size(); ++i)
                    dvdt.set(i, {-pos.x[i], 0, 0});
            }

            static void quadratic_acceleration(real t, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {0, 12 * t * t, -12 * t * t});
            }

            void expect_polynomial_solution()
            {
                const auto& [pos, vel] = solver.get_sol();
                const auto& [pos_x, pos_y, pos_z] = pos;
                const auto& [vel_x, vel_y, vel_z] = vel;
                const auto tolerance = 256 * std::numeric_limits<real>::epsilon();
                EXPECT_NEAR(pos_y[0], 16, tolerance);
                EXPECT_NEAR(vel_y[0], 32, tolerance);
                EXPECT_NEAR(pos_z[0], -16, tolerance);
                EXPECT_NEAR(vel_z[0], -32, tolerance);
            }

            void reset_pair()
            {
                initial.resize(2);
                initial.pos.x[1] = -1;
                solver.reset(0, initial);
            }

            void expect_failed_steps()
            {
                auto fail = [](real, const auto&, auto&) { throw std::runtime_error("Evaluation failed"); };
                EXPECT_THROW(solver.step(fail), std::runtime_error);
                EXPECT_THROW(solver.step(fail, real{0.125}), std::runtime_error);
                EXPECT_EQ(solver.get_t(), 1);
                EXPECT_EQ(solver.get_nstep(), 4u);
            }

            void expect_same_solution(const ode::OdeAdamsBashforth<real>& reference)
            {
                const auto& [ref_pos, ref_vel] = reference.get_sol();
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                EXPECT_EQ(sol_pos.x, ref_pos.x);
                EXPECT_EQ(sol_vel.x, ref_vel.x);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(AdamsBashforthTest, Scalars);

    TYPED_TEST(AdamsBashforthTest, ReusesHistoryAcrossSolveCalls)
    {
        this->solver.solve_steps(this->quadratic_acceleration, 3);
        EXPECT_EQ(this->solver.get_neval(), 12u);
        this->solver.solve_steps(this->quadratic_acceleration, 5);
        EXPECT_EQ(this->solver.get_neval(), 17u);
        EXPECT_EQ(this->solver.get_nstep(), 8u);
        EXPECT_EQ(this->solver.get_t(), 2);
        this->expect_polynomial_solution();
    }

    TYPED_TEST(AdamsBashforthTest, ShortenedEndpointAndReturnRestartHistory)
    {
        this->solver.solve_fixed(this->oscillator, TypeParam{1.125}, ode::EndpointPolicy::Exact);
        EXPECT_EQ(this->solver.get_t(), 1.125);
        EXPECT_EQ(this->solver.get_neval(), 17u);
        this->solver.solve_steps(this->oscillator, 4);
        EXPECT_EQ(this->solver.get_neval(), 30u);
        EXPECT_EQ(this->solver.get_t(), 2.125);
    }

    TYPED_TEST(AdamsBashforthTest, ResetRebuildsHistoryForNewParticleCount)
    {
        this->solver.solve_steps(this->oscillator, 5);
        this->reset_pair();
        this->solver.solve_steps(this->oscillator, 4);
        EXPECT_EQ(this->solver.get_neval(), 13u);
        const auto& state = this->solver.get_sol();
        EXPECT_NEAR(state.pos.x[1], -std::cos(1.0), 0.001);
        EXPECT_EQ(state.pos.x[1], -state.pos.x[0]);
    }

    TYPED_TEST(AdamsBashforthTest, FailedStepsPreservePreviousHistory)
    {
        this->solver.solve_steps(this->oscillator, 4);
        auto reference = this->solver;
        this->expect_failed_steps();
        this->solver.step(this->oscillator);
        reference.step(this->oscillator);
        EXPECT_EQ(this->solver.get_neval(), 14u);
        this->expect_same_solution(reference);
    }

    TYPED_TEST(AdamsBashforthTest, OscillatorConvergesAtFourthOrder)
    {
        const auto error = [&](std::size_t steps)
        {
            ode::OdeAdamsBashforth<TypeParam> solver(TypeParam{4} / static_cast<TypeParam>(steps));
            solver.initialize(0, this->initial);
            solver.solve_steps(this->oscillator, steps);
            const auto& [pos, vel] = solver.get_sol();
            return std::hypot(pos.x[0] - std::cos(4.0), vel.x[0] + std::sin(4.0));
        };
        EXPECT_NEAR(error(32) / error(64), 16.0, 2.0);
    }
}
