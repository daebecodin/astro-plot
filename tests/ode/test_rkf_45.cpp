/* Check Fehlberg stages, error control and fifth-order convergence. */
#include "ode/adaptive/ode_rkf_45.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
    using namespace astro;
    template<math::floating_point real>
    class RKF45Test : public ::testing::Test
    {
        protected:
            ode::state<real> initial;
            ode::ode_rkf45<real> solver{1};

            void SetUp() override
            {
                initial.resize(1);
                initial.pos.x[0] = 1;
                solver.initialize(0, initial);
            }

            static void oscillator(real, const ode::state<real>& state, ode::derivative<real>& out)
            {
                out.drdt = state.vel;
                out.dvdt.set(0, {-state.pos.x[0], 0, 0});
            }

            /* Hold the spacing constant to isolate the order of the accepted solution. */
            real global_error(real dt)
            {
                solver.reset(0, initial);
                solver.set_dt_bounds(dt, dt);
                solver.set_tolerances(1, 0);
                solver.solve(oscillator, 4);
                const auto& [pos, vel] = solver.get_sol();
                return std::hypot(pos.x[0] - std::cos(real{4}), vel.x[0] + std::sin(real{4}));
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(RKF45Test, Scalars);

    TYPED_TEST(RKF45Test, StageTimesAndFifthOrderWeights)
    {
        using real = TypeParam;
        constexpr real times[] = {0, 0.25, 0.375, real{12}/13, 1, 0.5};
        std::size_t calls = 0;
        auto rhs = [&](real t, const auto& state, auto& out)
        {
            ASSERT_LT(calls, 6u);
            EXPECT_EQ(t, times[calls++]);
            out.drdt = state.vel;
            out.dvdt.set(0, {0, 0, t*t*t*t});
        };
        this->solver.set_tolerances(1, 0);
        this->solver.step(rhs);
        EXPECT_EQ(calls, 6u);
        /* Integrating z'' = t⁴ gives v_z(1) = 1/5. The fourth-order weights miss this. */
        EXPECT_NEAR(this->solver.get_sol().vel.z[0], 0.2, 8 * std::numeric_limits<real>::epsilon());
    }

    TYPED_TEST(RKF45Test, LastParticleVelocityControlsTheNextStep)
    {
        using real = TypeParam;
        auto& solver = this->solver;
        this->initial.resize(2);
        solver.initialize(0, this->initial);
        /* For y' = t⁴ over [0, 1], the estimates differ by 1/2080.
         * Choosing atol = 32/2080 gives E = 1/32 and dt_next = 0.9 × 2.
         */
        solver.set_tolerances(real{32}/2080, 0);
        auto rhs = [](real t, const auto& state, auto& out)
        {
            out.drdt = state.pos;
            out.drdt.x[0] = 0;
            out.dvdt = out.drdt;
            out.dvdt.z[1] = t*t*t*t;
        };
        solver.step(rhs);
        EXPECT_NEAR(solver.get_dt(), 1.8, 1000 * std::numeric_limits<real>::epsilon());
    }

    TYPED_TEST(RKF45Test, FifthOrderGlobalConvergence)
    {
        const auto coarse = this->global_error(0.5);
        const auto fine = this->global_error(0.25);
        EXPECT_GT(coarse / fine, 24);
        EXPECT_LT(coarse / fine, 40);
    }

    TYPED_TEST(RKF45Test, RejectionPreservesInitialStateAndResetClearsCounters)
    {
        auto& solver = this->solver;
        solver.set_max_retries(0);
        EXPECT_THROW(solver.step(this->oscillator), std::runtime_error);
        EXPECT_EQ(solver.get_t(), 0);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1);
        EXPECT_EQ(solver.get_sol().vel.x[0], 0);
        EXPECT_EQ(solver.get_neval(), 6u);
        EXPECT_EQ(solver.get_nreject(), 1u);
        solver.reset(2, this->initial);
        EXPECT_EQ(solver.get_nreject(), 0u);
        EXPECT_EQ(solver.get_neval(), 0u);
        EXPECT_EQ(solver.get_max_retries(), 0u);
    }

    TYPED_TEST(RKF45Test, FailedStageCanBeRetried)
    {
        auto& solver = this->solver;
        auto rhs = [&](TypeParam t, const auto& state, auto& out)
        {
            if (solver.get_neval() == 3)
                throw std::runtime_error("Stage failed");
            this->oscillator(t, state, out);
        };
        EXPECT_THROW(solver.step(rhs), std::runtime_error);
        EXPECT_EQ(solver.get_neval(), 3u);
        EXPECT_EQ(solver.get_t(), 0);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1);
        solver.step(this->oscillator);
        EXPECT_GT(solver.get_nreject(), 0u);
        EXPECT_EQ(solver.get_nstep(), 1u);
        EXPECT_EQ(solver.get_neval(), 3 + 6 * (1 + solver.get_nreject()));
        EXPECT_NEAR(solver.get_sol().pos.x[0], std::cos(solver.get_t()), 2e-6);
    }

    TYPED_TEST(RKF45Test, ZeroErrorGrowsStepAndWorkspaceResizes)
    {
        auto& solver = this->solver;
        solver.step(this->oscillator, 0.125);
        ode::state<TypeParam> stationary;
        stationary.resize(3);
        solver.initialize(0, stationary);
        solver.set_dt(0.125);
        solver.set_dt_max(0.5);
        auto zero = [](TypeParam, const auto& state, auto& out)
        {
            ASSERT_EQ(out.size(), 3u);
            out.drdt = state.vel;
            out.dvdt = state.pos;
        };
        solver.step(zero);
        EXPECT_EQ(solver.get_t(), 0.125);
        EXPECT_EQ(solver.get_dt(), 0.5);
        EXPECT_EQ(solver.get_neval(), 6u);
        EXPECT_EQ(solver.get_sol().pos.z[2], 0);
    }
}
