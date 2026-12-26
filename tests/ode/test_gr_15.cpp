#include "ode/adaptive/ode_gr_15.h"

#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>

namespace
{
    using namespace astro;
    /** t^15 is the first monomial beyond the exactness of eight-node Radau quadrature. */
    double quadrature_error(double dt)
    {
        ode::state<double> initial;
        initial.resize(1);
        ode::ode_gr15<double> solver(dt);
        solver.initialize(0, initial);
        solver.set_dt_bounds(dt, dt);
        solver.set_tolerances(100, 0);
        auto rhs = [](double t, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {0, 0, std::pow(t, 15)});
        };
        solver.solve(rhs, 1);
        return std::abs(solver.get_sol().vel.z[0] - 1.0 / 16);
    }

    TEST(GR15Test, FifteenthOrderConvergence)
    {
        EXPECT_NEAR(std::log2(quadrature_error(1) / quadrature_error(0.5)), 15, 0.1);
    }

    TEST(GR15Test, SeventhCoefficientControlsRetries)
    {
        ode::state<double> initial;
        initial.resize(1);
        ode::ode_gr15<double> solver(1, ode::ode_gr15<double>::controller::global);
        solver.initialize(0, initial);
        solver.set_tolerances(1.0 / 128, 0);
        auto rhs = [](double t, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {std::pow(t, 7), 0, 0});
        };
        /* The trial coefficient is dt^7. The retry uses 0.9 / 128^(1/7). */
        solver.step(rhs);
        EXPECT_EQ(solver.get_nreject(), 1u);
        EXPECT_NEAR(solver.get_t(), 0.45, 1e-12);
        EXPECT_NEAR(solver.get_sol().vel.x[0], std::pow(0.45, 8) / 8, 1e-14);
    }

    TEST(GR15Test, PRS23UsesShortestTimescaleAcrossBodiesAndAxes)
    {
        using Solver = ode::ode_gr15<double>;
        Solver solver(1);
        EXPECT_EQ(solver.get_controller(), Solver::controller::prs23);
        ode::state<double> initial;
        initial.resize(3);
        solver.initialize(0, initial);
        auto rhs = [](double t, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {1000 + t, 0, 0});
            out.dvdt.set(1, {0, 0, 1 + t*t});
            out.dvdt.set(2, {0, 0, 0});
        };
        /* At t=1 the second body has a = jerk = snap = 2 and timescale 1. */
        solver.set_tolerances(0, 1.0 / (128 * 5040));
        solver.step(rhs);
        EXPECT_EQ(solver.get_t(), 1);
        EXPECT_NEAR(solver.get_dt(), 0.5, 1e-10);
        solver.set_controller(Solver::controller::global);
        EXPECT_EQ(solver.get_controller(), Solver::controller::global);
        EXPECT_EQ(solver.get_t(), 1);
    }

    TEST(GR15Test, PRS23RetriesAnOversizedConvergedStep)
    {
        ode::state<double> initial;
        initial.resize(1);
        ode::ode_gr15<double> solver(1);
        solver.initialize(0, initial);
        solver.set_tolerances(0, std::pow(0.125, 7) / 5040);
        auto rhs = [](double t, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {1 + t*t, 0, 0});
        };
        solver.step(rhs);
        EXPECT_EQ(solver.get_nreject(), 1u);
        EXPECT_NEAR(solver.get_t(), 0.125, 1e-10);
        EXPECT_NEAR(solver.get_sol().vel.x[0], 0.125 + std::pow(0.125, 3)/3, 1e-10);
    }

    TEST(GR15Test, ReusesPolynomialPredictionError)
    {
        /* For t^8 the extrapolation error repeats on equal intervals. After two
         * steps the corrected guess already fits all seven nonzero nodes.
         */
        ode::state<double> initial;
        initial.resize(1);
        ode::ode_gr15<double> solver(1);
        solver.initialize(0, initial);
        solver.set_tolerances(1e6, 0);
        double first_guess = 0;
        const double first_node = 2 + ode::coefficients::gr15<double>::nodes[1];
        auto rhs = [&](double t, const auto& state, auto& out)
        {
            if (t == first_node && first_guess == 0)
                first_guess = state.vel.x[0];
            out.drdt = state.vel;
            out.dvdt.set(0, {std::pow(t, 8), 0, 0});
        };
        solver.step(rhs, 1);
        solver.step(rhs, 1);
        auto cold = solver;
        cold.reset(2, solver.get_sol());
        solver.step(rhs, 1);
        /* Compare the warm guess with the same node after a full cold sweep. */
        double corrected = 0;
        auto observe = [&](double t, const auto& state, auto& out)
        {
            if (t == first_node)
                corrected = state.vel.x[0];
            rhs(t, state, out);
        };
        cold.step(observe, 1);
        EXPECT_NE(first_guess, 0);
        EXPECT_NEAR(first_guess, corrected, 1e-9);
        EXPECT_NEAR(solver.get_sol().vel.x[0], std::pow(3., 9)/9, 1e-10);
    }

    template<math::floating_point real>
    class GR15StepTest : public ::testing::Test
    {
        protected:
            ode::state<real> initial;
            ode::ode_gr15<real> solver{1};

            void SetUp() override
            {
                initial.resize(1);
                initial.vel.y[0] = 1;
                solver.initialize(0, initial);
            }

            static void drag(real, const ode::state<real>& state, ode::derivative<real>& out)
            {
                out.drdt = state.vel;
                out.dvdt.set(0, {0, -state.vel.y[0], 0});
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(GR15StepTest, Scalars);

    TYPED_TEST(GR15StepTest, ConstantAccelerationAndBoundedGrowth)
    {
        auto& solver = this->solver;
        solver.set_dt_max(2);
        auto rhs = [](TypeParam, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {2, 0, -4});
        };
        solver.step(rhs);
        EXPECT_EQ(solver.get_neval(), 9u);
        EXPECT_EQ(solver.get_dt(), 2);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1);
        EXPECT_EQ(solver.get_sol().pos.y[0], 1);
        EXPECT_EQ(solver.get_sol().pos.z[0], -2);
        EXPECT_EQ(solver.get_sol().vel.z[0], -4);
    }

    TYPED_TEST(GR15StepTest, RetryAndResetWithVelocityDependentForce)
    {
        auto& solver = this->solver;
        solver.set_max_retries(0);
        EXPECT_THROW(solver.step(this->drag, 10), std::runtime_error);
        EXPECT_EQ(solver.get_t(), 0);
        EXPECT_EQ(solver.get_nreject(), 1u);
        EXPECT_EQ(solver.get_sol().vel.y[0], 1);
        solver.set_max_retries(100);
        solver.solve(this->drag, 2);
        EXPECT_NEAR(solver.get_sol().vel.y[0], std::exp(-2.), 2e-6);
        EXPECT_NEAR(solver.get_sol().pos.y[0], 1 - std::exp(-2.), 2e-6);

        solver.reset(3, this->initial);
        auto coast = [](TypeParam, const auto& state, auto& out)
        {
            out.drdt = state.vel;
            out.dvdt.set(0, {0, 0, 0});
        };
        solver.step(coast, 1);
        EXPECT_EQ(solver.get_neval(), 9u);
        EXPECT_EQ(solver.get_t(), 4);
        EXPECT_EQ(solver.get_sol().pos.y[0], 1);
    }

    TYPED_TEST(GR15StepTest, CallbackFailurePreservesAcceptedHistory)
    {
        auto& solver = this->solver;
        solver.step(this->drag, TypeParam{0.125});
        auto reference = solver;
        auto fail = [](TypeParam t, const auto& state, auto& out)
        {
            if (t > TypeParam{0.125})
                throw std::runtime_error("Stage failed");
            out.drdt = state.vel;
            out.dvdt.set(0, {0, -state.vel.y[0], 0});
        };
        EXPECT_THROW(solver.step(fail), std::runtime_error);
        EXPECT_EQ(solver.get_t(), reference.get_t());
        solver.step(this->drag);
        reference.step(this->drag);
        EXPECT_EQ(solver.get_sol().vel.y, reference.get_sol().vel.y);
        EXPECT_EQ(solver.get_dt(), reference.get_dt());
    }
}
