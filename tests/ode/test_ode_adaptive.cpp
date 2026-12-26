/* Exercise adaptive configuration and retries independently of a specific integration method. */
#include "ode/core/ode_adaptive.h"

#include "test_system.h"

#include <gtest/gtest.h>
#include <deque>
#include <utility>
#include <limits>
#include <stdexcept>

namespace
{
    using namespace astro;
    template<math::floating_point real>
    struct AdaptiveSolver : ode::ode_adaptive<AdaptiveSolver<real>, real>
    {
        using Base = ode::ode_adaptive<AdaptiveSolver<real>, real>;
        using Base::clamp_timestep;
        explicit AdaptiveSolver(real dt) : Base("Test", "Adaptive", dt) {}

        /** Script the controller while computing a real candidate from the callback. */
        std::deque<typename Base::step_result> results;

        private:
            friend Base;
            ode::state<real> trial_;
            ode::derivative<real> slope_;

            typename Base::step_result step_(ode::ode_function<real> auto& function, real dt)
            {
                const auto result = results.at(0);
                results.pop_front();
                slope_.resize(this->get_size());
                this->evaluate(function, this->t_, this->sol_, slope_);
                trial_ = this->sol_;
                ode::add_scaled(trial_, slope_, dt);
                return result;
            }

            void commit_() noexcept { std::swap(this->sol_, trial_); }
    };

    template<typename real>
    class OdeAdaptiveTest : public ::testing::Test
    {
        protected:
            AdaptiveSolver<real> solver{real{0.25}};
            const ode::testing::TestSystem<real> system{};

            void initialize(real t = 0)
            {
                ode::state<real> state;
                state.resize(1);
                state.pos.x[0] = 1;
                state.vel.x[0] = 2;
                solver.initialize(t, state);
            }

            void expect_initial_solution() const
            {
                EXPECT_EQ(solver.get_t(), 0);
                EXPECT_EQ(solver.get_nstep(), 0u);
                EXPECT_EQ(solver.get_sol().pos.x[0], 1);
                EXPECT_EQ(solver.get_sol().vel.x[0], 2);
            }
    };

    using ScalarTypes = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OdeAdaptiveTest, ScalarTypes);

    TYPED_TEST(OdeAdaptiveTest, CallbacksSkipRejectedAttempts)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.results = {{2, 0.125}, {0, 0.25}, {0, 0.25}, {2, 0.125}, {0, 0.25}};
        std::size_t calls = 0;
        auto accepted = [&] { EXPECT_EQ(solver.get_nstep(), ++calls); };
        solver.solve(this->system, 0.25, accepted);
        solver.solve_steps(this->system, 1, accepted);
        EXPECT_EQ(calls, 3u);
        EXPECT_EQ(solver.get_last_dt(), 0.125);
        EXPECT_EQ(solver.get_dt(), 0.25);
        EXPECT_EQ(solver.get_nreject(), 2u);
    }

    TYPED_TEST(OdeAdaptiveTest, Defaults)
    {
        using real = TypeParam;
        const auto& solver = this->solver;
        EXPECT_EQ(solver.get_dt(), real{0.25});
        EXPECT_EQ(solver.get_atol(), real{1e-6});
        EXPECT_EQ(solver.get_rtol(), real{1e-6});
        EXPECT_EQ(solver.get_dt_min(), std::numeric_limits<real>::min());
        EXPECT_EQ(solver.get_dt_max(), std::numeric_limits<real>::max());
        EXPECT_EQ(solver.get_nreject(), 0u);
        EXPECT_EQ(solver.get_max_retries(), 100u);
        EXPECT_THROW(AdaptiveSolver<real>{0}, std::invalid_argument);
    }

    TYPED_TEST(OdeAdaptiveTest, IndividualAndPairedUpdates)
    {
        using real = TypeParam;
        auto& solver = this->solver;
        solver.set_tolerances(real{1e-8}, real{1e-4});
        solver.set_atol(0);
        EXPECT_EQ(solver.get_atol(), 0);
        EXPECT_EQ(solver.get_rtol(), real{1e-4});

        solver.set_tolerances(real{1e-8}, 0);
        solver.set_rtol(real{1e-5});
        EXPECT_EQ(solver.get_atol(), real{1e-8});
        EXPECT_EQ(solver.get_rtol(), real{1e-5});
    }

    TYPED_TEST(OdeAdaptiveTest, InvalidUpdatesPreserveBothTolerances)
    {
        using real = TypeParam;
        using Limits = std::numeric_limits<real>;
        auto& solver = this->solver;
        solver.set_tolerances(0, real{1e-4});
        EXPECT_THROW(solver.set_rtol(0), std::invalid_argument);
        EXPECT_THROW(solver.set_tolerances(0, 0), std::invalid_argument);
        for (real invalid : {real{-1}, Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW(solver.set_atol(invalid), std::invalid_argument);
            EXPECT_THROW(solver.set_rtol(invalid), std::invalid_argument);
            EXPECT_THROW(solver.set_tolerances(real{1}, invalid), std::invalid_argument);
            EXPECT_EQ(solver.get_atol(), 0);
            EXPECT_EQ(solver.get_rtol(), real{1e-4});
        }
    }

    TYPED_TEST(OdeAdaptiveTest, TighteningBoundsClampsCurrentStep)
    {
        auto& solver = this->solver;
        solver.set_dt_bounds(0.125, 1);
        EXPECT_EQ(solver.get_dt(), 0.25);
        solver.set_dt_min(0.5);
        EXPECT_EQ(solver.get_dt(), 0.5);
        solver.set_dt(1);
        solver.set_dt_max(0.5);
        EXPECT_EQ(solver.get_dt(), 0.5);
        EXPECT_EQ(solver.get_dt_min(), solver.get_dt_max());
    }

    TYPED_TEST(OdeAdaptiveTest, InvalidBoundsPreserveConfiguration)
    {
        using real = TypeParam;
        using Limits = std::numeric_limits<real>;
        auto& solver = this->solver;
        solver.set_dt_bounds(0.125, 1);
        for (real invalid : {real{0}, real{-1}, Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW(solver.set_dt_min(invalid), std::invalid_argument);
            EXPECT_THROW(solver.set_dt_max(invalid), std::invalid_argument);
            EXPECT_THROW(solver.set_dt(invalid), std::invalid_argument);
        }
        EXPECT_THROW(solver.set_dt_bounds(2, 1), std::invalid_argument);
        EXPECT_EQ(solver.get_dt_min(), 0.125);
        EXPECT_EQ(solver.get_dt_max(), 1);
        EXPECT_EQ(solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeAdaptiveTest, ExplicitStepMustBeWithinInclusiveBounds)
    {
        using real = TypeParam;
        auto& solver = this->solver;
        ode::ode_base<AdaptiveSolver<real>, real>& base = solver;
        solver.set_dt_bounds(0.125, 1);
        solver.set_dt(0.125);
        EXPECT_THROW(solver.set_dt(0.0625), std::invalid_argument);
        EXPECT_EQ(solver.get_dt(), 0.125);
        base.set_dt(1);
        EXPECT_THROW(base.set_dt(2), std::invalid_argument);
        EXPECT_EQ(solver.get_dt(), 1);
        EXPECT_THROW(AdaptiveSolver<real>{std::numeric_limits<real>::denorm_min()}, std::invalid_argument);
    }

    TYPED_TEST(OdeAdaptiveTest, ControllerProposalsDoNotModifyCurrentStep)
    {
        using Limits = std::numeric_limits<TypeParam>;
        auto& solver = this->solver;
        solver.set_dt_bounds(0.125, 1);
        EXPECT_EQ(solver.clamp_timestep(0.0625), 0.125);
        EXPECT_EQ(solver.clamp_timestep(0.5), 0.5);
        EXPECT_EQ(solver.clamp_timestep(2), 1);
        EXPECT_THROW((void)solver.clamp_timestep(Limits::infinity()), std::range_error);
        EXPECT_THROW((void)solver.clamp_timestep(Limits::quiet_NaN()), std::range_error);
        EXPECT_EQ(solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeAdaptiveTest, RetryLimitIsIndependentOfRejections)
    {
        auto& solver = this->solver;
        solver.set_max_retries(0);
        EXPECT_EQ(solver.get_max_retries(), 0u);
        solver.set_max_retries(3);
        EXPECT_EQ(solver.get_max_retries(), 3u);
        EXPECT_EQ(solver.get_nreject(), 0u);
    }

    TYPED_TEST(OdeAdaptiveTest, AcceptsBoundaryAndClampsNextStep)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_dt_max(0.5);
        solver.set_max_retries(0);
        solver.results = {{1, 2}};
        solver.step(this->system);
        EXPECT_EQ(solver.get_t(), 0.25);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1.5);
        EXPECT_EQ(solver.get_dt(), 0.5);
        EXPECT_EQ(solver.get_nstep(), 1u);
        EXPECT_EQ(solver.get_nreject(), 0u);
        EXPECT_EQ(solver.get_neval(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, RetriesFromAcceptedStateWithFreshBudgetPerStep)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_max_retries(2);
        solver.results = {{3, 0.125}, {2, 0.0625}, {0.5, 0.25}, {2, 0.125}, {0, 0.5}};
        solver.step(this->system);
        EXPECT_EQ(solver.get_t(), 0.0625);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1.125);
        EXPECT_EQ(solver.get_dt(), 0.25);
        EXPECT_EQ(solver.get_nreject(), 2u);
        solver.step(this->system);
        EXPECT_EQ(solver.get_t(), 0.1875);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1.375);
        EXPECT_EQ(solver.get_dt(), 0.5);
        EXPECT_EQ(solver.get_nstep(), 2u);
        EXPECT_EQ(solver.get_nreject(), 3u);
        EXPECT_EQ(solver.get_neval(), 5u);
    }

    TYPED_TEST(OdeAdaptiveTest, MinimumStepStopsRetries)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_dt_min(0.125);
        solver.results = {{2, 0.0625}, {2, 0.0625}};
        EXPECT_THROW(solver.step(this->system), std::runtime_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_dt(), 0.125);
        EXPECT_EQ(solver.get_nreject(), 2u);
        EXPECT_EQ(solver.get_neval(), 2u);
    }

    TYPED_TEST(OdeAdaptiveTest, RejectsNonshrinkingRetry)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.results = {{2, 0.5}};
        EXPECT_THROW(solver.step(this->system), std::runtime_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_dt(), 0.25);
        EXPECT_EQ(solver.get_nreject(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, LimitExcludesInitialAttempt)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_max_retries(1);
        solver.results = {{2, 0.125}, {2, 0.0625}, {0, 0.25}};
        EXPECT_THROW(solver.step(this->system), std::runtime_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_nreject(), 2u);
        EXPECT_EQ(solver.get_neval(), 2u);
        EXPECT_EQ(solver.get_dt(), 0.125);
        solver.step(this->system);
        EXPECT_EQ(solver.get_t(), 0.125);
    }

    TYPED_TEST(OdeAdaptiveTest, InvalidControllerResultsNeverCommit)
    {
        using Limits = std::numeric_limits<TypeParam>;
        this->initialize();
        auto& solver = this->solver;
        solver.results = {{-1, 1}, {Limits::quiet_NaN(), 1}, {Limits::infinity(), 1},
                          {0, Limits::quiet_NaN()}};
        for (int i = 0; i < 3; ++i)
            EXPECT_THROW(solver.step(this->system), std::domain_error);
        EXPECT_THROW(solver.step(this->system), std::range_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_neval(), 4u);
        EXPECT_EQ(solver.get_nreject(), 0u);
        EXPECT_EQ(solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeAdaptiveTest, CallbackFailureAfterRejection)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.results = {{2, 0.125}, {0, 1}};
        auto callback = [&](TypeParam t, const auto& state, auto& out)
        {
            if (solver.get_neval() == 1)
                throw std::runtime_error("Derivative failed");
            this->system(t, state, out);
        };
        EXPECT_THROW(solver.step(callback), std::runtime_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_neval(), 1u);
        EXPECT_EQ(solver.get_nreject(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, RequiresInitializationAndAdvancingTime)
    {
        auto& solver = this->solver;
        solver.results = {{0, 1}};
        EXPECT_THROW(solver.step(this->system), std::logic_error);
        this->initialize(std::numeric_limits<TypeParam>::max());
        EXPECT_THROW(solver.step(this->system), std::range_error);
        EXPECT_EQ(solver.get_neval(), 0u);
        EXPECT_EQ(solver.results.size(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, ExplicitStepUsesRequestedFirstAttempt)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_dt_bounds(0.125, 1);
        solver.results = {{0, 0.125}, {2, 0.25}, {0, 1}};
        EXPECT_THROW(solver.step(this->system, 0.0625), std::invalid_argument);
        EXPECT_THROW(solver.step(this->system, 2), std::invalid_argument);
        EXPECT_EQ(solver.get_neval(), 0u);
        solver.step(this->system, 0.5);
        EXPECT_EQ(solver.get_t(), 0.5);
        EXPECT_EQ(solver.get_dt(), 0.125);
        solver.step(this->system, 1);
        EXPECT_EQ(solver.get_t(), 0.75);
        EXPECT_EQ(solver.get_dt(), 1);
        EXPECT_EQ(solver.get_nreject(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, SolveStepsCountsAcceptedSteps)
    {
        auto& solver = this->solver;
        solver.solve_steps(this->system, 0);
        EXPECT_THROW(solver.solve_steps(this->system, 1), std::logic_error);
        this->initialize();
        solver.results = {{2, 0.125}, {0, 0.5}, {1, 0.25}, {0, 1}};
        solver.solve_steps(this->system, 2);
        EXPECT_EQ(solver.get_nstep(), 2u);
        EXPECT_EQ(solver.get_nreject(), 1u);
        EXPECT_EQ(solver.get_neval(), 3u);
        EXPECT_EQ(solver.get_t(), 0.625);
        ode::solve_steps(solver, this->system, 1);
        EXPECT_EQ(solver.get_t(), 0.875);
        EXPECT_EQ(solver.get_nstep(), 3u);
    }

    TYPED_TEST(OdeAdaptiveTest, DurationIsRelativeAndFinalRemainderMayBeShort)
    {
        this->initialize(2);
        auto& solver = this->solver;
        solver.set_dt_min(0.125);
        solver.results = {{0, 0.5}, {1, 0.25}, {0, 0.5}};
        solver.solve(this->system, 0.3125);
        EXPECT_EQ(solver.get_t(), 2.3125);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1.625);
        EXPECT_EQ(solver.get_dt(), 0.25);
        EXPECT_EQ(solver.get_dt_min(), 0.125);
        solve(solver, this->system, 0.0625);
        EXPECT_EQ(solver.get_t(), 2.375);
        EXPECT_EQ(solver.get_nstep(), 3u);
        EXPECT_EQ(solver.get_dt(), 0.5);
    }

    TYPED_TEST(OdeAdaptiveTest, RetryRecomputesRemainingDuration)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.results = {{2, 0.0625}, {0, 0.5}, {0, 0.25}};
        ode::solve(solver, this->system, 0.1875);
        EXPECT_EQ(solver.get_t(), 0.1875);
        EXPECT_EQ(solver.get_sol().pos.x[0], 1.375);
        EXPECT_EQ(solver.get_nstep(), 2u);
        EXPECT_EQ(solver.get_nreject(), 1u);
    }

    TYPED_TEST(OdeAdaptiveTest, RejectedShortRemainderCannotGrowPastTarget)
    {
        this->initialize();
        auto& solver = this->solver;
        solver.set_dt_min(0.125);
        solver.results = {{2, 0.03125}};
        EXPECT_THROW(solver.solve(this->system, 0.0625), std::runtime_error);
        this->expect_initial_solution();
        EXPECT_EQ(solver.get_nreject(), 1u);
        EXPECT_EQ(solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeAdaptiveTest, SolveChecksTargetBeforeEvaluation)
    {
        auto& solver = this->solver;
        EXPECT_THROW(solver.solve(this->system, 1), std::logic_error);
        this->initialize(1);
        using Limits = std::numeric_limits<TypeParam>;
        for (TypeParam duration : {TypeParam{0}, TypeParam{-1}, Limits::infinity(), Limits::quiet_NaN()})
            EXPECT_THROW(solver.solve(this->system, duration), std::invalid_argument);
        EXPECT_THROW(solver.solve(this->system, Limits::min()), std::range_error);
        EXPECT_EQ(solver.get_neval(), 0u);
        EXPECT_EQ(solver.get_t(), 1);
    }

    TYPED_TEST(OdeAdaptiveTest, SolveAvoidsExtraRoundoffStep)
    {
        this->initialize();
        auto& solver = this->solver;
        const TypeParam dt = TypeParam{1} / 10;
        solver.set_dt(dt);
        solver.results.assign(10, {0, dt});
        solver.solve(this->system, 1);
        EXPECT_EQ(solver.get_nstep(), 10u);
        EXPECT_NEAR(solver.get_t(), 1, 4 * std::numeric_limits<TypeParam>::epsilon());
    }
}
