/** @file test_euler.cpp
 * @brief Verify scaled state updates and Forward Euler through its public interface.
 */
#include "ode/fixed/ode_euler.h"

#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>

namespace
{
    template<typename real>
    class EulerTest : public ::testing::Test
    {
        protected:
            void initialize_pair(ode::State<real>& state, ode::Derivative<real>& slope)
            {
                state.resize(2);
                slope.resize(2);
                auto& [pos, vel] = state;
                pos.set(1, {4, 5, 6});
                vel.set(1, {7, 8, 9});
                auto& [drdt, dvdt] = slope;
                drdt.set(1, {2, 4, 6});
                dvdt.set(1, {-2, -4, -6});
            }

            void expect_scaled_pair(const ode::State<real>& state)
            {
                const auto& [vel_x, vel_y, vel_z] = state.vel;
                EXPECT_EQ(state.pos.x[0], 0);
                EXPECT_EQ(state.pos.x[1], 3);
                EXPECT_EQ(state.pos.y[1], 3);
                EXPECT_EQ(state.pos.z[1], 3);
                EXPECT_EQ(vel_x[1], 8);
                EXPECT_EQ(vel_y[1], 10);
                EXPECT_EQ(vel_z[1], 12);
            }

            void check_wrong_length(ode::State<real>& state, ode::Derivative<real>& slope)
            {
                state.resize(2);
                slope.resize(1);
                auto& [drdt, dvdt] = slope;
                drdt.x[0] = 1;
                EXPECT_THROW(ode::add_scaled(state, slope, real{1}), std::invalid_argument);
            }

            void set_motion(ode::State<real>& s)
            {
                s.resize(1);
                auto& [start_pos, start_vel] = s;
                start_pos.x[0] = 1;
                start_vel.x[0] = 2;
            }

            static void time_acceleration(real t, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                auto& [drdt, dvdt] = out;
                drdt = state.vel;
                dvdt.set(0, {t, 0, 0});
            }

            void expect_short_step(const ode::OdeEuler<real>& solver)
            {
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                EXPECT_EQ(sol_pos.x[0], 1.5);
                EXPECT_EQ(sol_vel.x[0], 3);
                EXPECT_EQ(solver.get_t(), 4.25);
                EXPECT_EQ(solver.get_dt(), 0.5);
                EXPECT_EQ(solver.get_neval(), 1u);
                EXPECT_EQ(solver.get_nstep(), 1u);
            }

            static void check_stage(const ode::Derivative<real>& out, std::size_t n, const real*& buffer)
            {
                ASSERT_EQ(out.size(), n);
                const auto& dvdt = out.dvdt;
                ASSERT_TRUE(out.valid_size());
                if (buffer)
                    EXPECT_EQ(buffer, dvdt.x.data());
                buffer = dvdt.x.data();
            }

            static auto checked_acceleration(std::size_t n)
            {
                return [n, buffer = static_cast<const real*>(nullptr)](real, const auto& state, auto& out) mutable
                {
                    ASSERT_NO_FATAL_FAILURE(check_stage(out, n, buffer));
                    auto& [drdt, dvdt] = out;
                    drdt = state.vel;
                    for (std::size_t i = 0; i < n; ++i)
                        dvdt.set(i, {0, 0, 4});
                };
            }

            void expect_vertical_motion(const ode::OdeEuler<real>& solver)
            {
                const auto& [sol_pos, sol_vel] = solver.get_sol();
                EXPECT_EQ(sol_pos.z.back(), 0.25);
                EXPECT_EQ(sol_vel.z.back(), 2);
            }

            static void oscillator(real, const ode::State<real>& state, ode::Derivative<real>& out)
            {
                const auto& [pos, vel] = state;
                auto& [drdt, dvdt] = out;
                drdt = vel;
                dvdt.set(0, {-pos.x[0], 0, 0});
            }

            static double error(std::size_t steps)
            {
                ode::State<real> s;
                s.resize(1);
                s.pos.x[0] = 1;
                ode::OdeEuler<real> solver{real{1} / steps};
                solver.initialize(0, s);
                solver.solve_steps(oscillator, steps);
                const auto& [pos, vel] = solver.get_sol();
                return std::hypot(pos.x[0] - std::cos(1.0), vel.x[0] + std::sin(1.0));
            }
    };
    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(EulerTest, Scalars);

    TYPED_TEST(EulerTest, SignedScaleUpdatesAllComponentsWithoutChangingSlope)
    {
        ode::State<TypeParam> state;
        ode::Derivative<TypeParam> slope;
        this->initialize_pair(state, slope);
        ode::add_scaled(state, slope, TypeParam{-0.5});
        this->expect_scaled_pair(state);
        EXPECT_EQ(slope.dvdt.z[1], -6);
    }

    TYPED_TEST(EulerTest, RejectsMismatchedStorageBeforeWriting)
    {
        ode::State<TypeParam> state;
        ode::Derivative<TypeParam> slope;
        this->check_wrong_length(state, slope);
        slope.resize(2);
        slope.dvdt.z.clear();
        EXPECT_THROW(ode::add_scaled(state, slope, TypeParam{1}), std::invalid_argument);
        EXPECT_EQ(state.pos.x[0], 0);
    }

    TYPED_TEST(EulerTest, UsesInitialVelocityAndOneEvaluation)
    {
        ode::State<TypeParam> s;
        this->set_motion(s);
        ode::OdeEuler<TypeParam> solver{0.5};
        solver.initialize(4, s);
        solver.solve_fixed(this->time_acceleration, 0.25, ode::EndpointPolicy::Exact);
        this->expect_short_step(solver);
        EXPECT_EQ(s.vel.x[0], 2);
    }

    TYPED_TEST(EulerTest, ReusesWorkspaceAndResizesAfterReset)
    {
        ode::State<TypeParam> s;
        ode::OdeEuler<TypeParam> solver{0.25};
        for (std::size_t n : {1u, 5u, 2u})
        {
            s.resize(n);
            solver.reset(0, s);
            auto rhs = this->checked_acceleration(n);
            solver.solve_steps(rhs, 2);
            this->expect_vertical_motion(solver);
        }
    }

    TYPED_TEST(EulerTest, FirstOrderConvergenceForHarmonicOscillator)
    {
        EXPECT_NEAR(this->error(64) / this->error(128), 2, 0.05);
    }
}
