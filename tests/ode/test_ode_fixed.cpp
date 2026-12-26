/* Verify fixed-step timing, endpoint selection and evaluation accounting. */
#include "test_integrator.h"
#include "test_system.h"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <vector>

namespace
{
    using namespace astro;
    using ode::testing::TestIntegrator;
    using ode::testing::TestSystem;
    using ode::endpoint_policy;

    /* Give each test a fresh one-particle state and a quarter-unit timestep. */
    template<typename real>
    class OdeFixedTest : public ::testing::Test
    {
        protected:
            TestIntegrator<real> solver{real{0.25}};
            const TestSystem<real> system{};
            ode::state<real> initial;

            void SetUp() override
            {
                initial.resize(1);
                auto& [initial_pos, initial_vel] = initial;
                initial_pos.x[0] = 1;
                initial_vel.x[0] = 2;
                solver.initialize(0, initial);
            }
    };

    using ScalarTypes = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OdeFixedTest, ScalarTypes);

    TYPED_TEST(OdeFixedTest, SingleStep)
    {
        this->solver.step(this->system);
        EXPECT_EQ(this->solver.get_t(), 0.25);
        EXPECT_EQ(this->solver.get_nstep(), 1u);
        EXPECT_EQ(this->solver.get_neval(), 2u);
    }

    TYPED_TEST(OdeFixedTest, ExplicitTimestep)
    {
        this->solver.step(this->system, 0.125);
        EXPECT_EQ(this->solver.get_t(), 0.125);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
        this->solver.step(this->system);
        EXPECT_EQ(this->solver.get_t(), 0.375);
    }

    TYPED_TEST(OdeFixedTest, CallbackIncludesShortenedFinalStep)
    {
        std::vector<TypeParam> times;
        auto accepted = [&] { times.push_back(this->solver.get_t()); };
        this->solver.solve(this->system, 0.375, accepted, endpoint_policy::exact);
        this->solver.solve_steps(this->system, 0, accepted);
        this->solver.solve_steps(this->system, 1, accepted);
        EXPECT_EQ(times, (std::vector<TypeParam>{0.25, 0.375, 0.625}));
    }

    TYPED_TEST(OdeFixedTest, RepeatedSteps)
    {
        this->solver.solve_steps(this->system, 100);
        EXPECT_EQ(this->solver.get_t(), 25);
        EXPECT_EQ(this->solver.get_nstep(), 100u);
        EXPECT_EQ(this->solver.get_neval(), 200u);
    }

    TYPED_TEST(OdeFixedTest, ZeroSteps)
    {
        TestIntegrator<TypeParam> fresh{1};
        EXPECT_NO_THROW(fresh.solve_steps(this->system, 0));
        this->solver.step(this->system);
        this->solver.solve_steps(this->system, 0);
        EXPECT_EQ(this->solver.get_t(), 0.25);
        EXPECT_EQ(this->solver.get_nstep(), 1u);
        EXPECT_EQ(this->solver.get_neval(), 2u);
    }

    TYPED_TEST(OdeFixedTest, DerivativeEvaluationCount)
    {
        std::size_t calls = 0;
        auto rhs = [&](TypeParam t, const auto& state, auto& out)
        {
            ++calls;
            this->system(t, state, out);
        };
        this->solver.solve(rhs, 1);
        EXPECT_EQ(calls, 8u);
        EXPECT_EQ(this->solver.get_neval(), calls);
        EXPECT_EQ(this->solver.get_nstep(), 4u);
    }

    TYPED_TEST(OdeFixedTest, DerivativeEvaluationTime)
    {
        std::vector<TypeParam> times;
        auto rhs = [&](TypeParam t, const auto& state, auto& out)
        {
            times.push_back(t);
            EXPECT_EQ(&state, &this->solver.get_sol());
            this->system(t, state, out);
        };
        this->solver.solve(rhs, 0.375, endpoint_policy::exact);
        const std::vector<TypeParam> expected{0, 0.125, 0.25, 0.3125};
        EXPECT_EQ(times, expected);
    }

    TYPED_TEST(OdeFixedTest, DerivativeException)
    {
        auto rhs = [&](TypeParam t, const auto& state, auto& out)
        {
            if (t > 0)
            {
                throw std::runtime_error("Failed midpoint evaluation");
            }
            this->system(t, state, out);
        };
        EXPECT_THROW(this->solver.step(rhs), std::runtime_error);
        EXPECT_EQ(this->solver.get_neval(), 1u);
        EXPECT_EQ(this->solver.get_nstep(), 0u);
        EXPECT_EQ(this->solver.get_t(), 0);
    }

    TYPED_TEST(OdeFixedTest, ExactEndpoint)
    {
        this->solver.solve(this->system, 0.625, endpoint_policy::exact);
        EXPECT_EQ(this->solver.get_t(), 0.625);
        EXPECT_EQ(this->solver.get_last_dt(), 0.125);
        EXPECT_EQ(this->solver.get_nstep(), 3u);
        EXPECT_EQ(this->solver.get_neval(), 6u);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeFixedTest, BeforeEndpoint)
    {
        this->solver.solve(this->system, 0.6875, endpoint_policy::fixed_step_before);
        EXPECT_EQ(this->solver.get_t(), 0.5);
        EXPECT_EQ(this->solver.get_nstep(), 2u);
        EXPECT_EQ(this->solver.get_neval(), 4u);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeFixedTest, AfterEndpoint)
    {
        this->solver.solve(this->system, 0.5625, endpoint_policy::fixed_step_after);
        EXPECT_EQ(this->solver.get_t(), 0.75);
        EXPECT_EQ(this->solver.get_nstep(), 3u);
        EXPECT_EQ(this->solver.get_neval(), 6u);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeFixedTest, NearestEndpoint)
    {
        this->solver.solve(this->system, 0.6875, endpoint_policy::fixed_step_nearest);
        EXPECT_EQ(this->solver.get_t(), 0.75);
        EXPECT_EQ(this->solver.get_nstep(), 3u);
        EXPECT_EQ(this->solver.get_neval(), 6u);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
        this->solver.solve(this->system, 0.5625, endpoint_policy::fixed_step);
        EXPECT_EQ(this->solver.get_t(), 1.25);
    }

    TYPED_TEST(OdeFixedTest, NearestMidpointTie)
    {
        this->solver.solve(this->system, 0.625, endpoint_policy::fixed_step_nearest);
        EXPECT_EQ(this->solver.get_t(), 0.5);
        EXPECT_EQ(this->solver.get_nstep(), 2u);
        EXPECT_EQ(this->solver.get_neval(), 4u);
        EXPECT_EQ(this->solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeFixedTest, NearestCanTakeZeroSteps)
    {
        this->solver.solve(this->system, 0.0625);
        EXPECT_EQ(this->solver.get_t(), 0);
        EXPECT_EQ(this->solver.get_nstep(), 0u);
        EXPECT_EQ(this->solver.get_neval(), 0u);
        this->solver.solve(this->system, 0.0625, endpoint_policy::exact);
        EXPECT_EQ(this->solver.get_t(), 0.0625);
        EXPECT_EQ(this->solver.get_nstep(), 1u);
    }

    TYPED_TEST(OdeFixedTest, NonzeroStartTime)
    {
        this->solver.reset(10, this->initial);
        this->solver.solve(this->system, 0.5);
        EXPECT_EQ(this->solver.get_t(), 10.5);
        EXPECT_EQ(this->solver.get_nstep(), 2u);
    }

    TYPED_TEST(OdeFixedTest, ConsecutiveSolves)
    {
        this->solver.solve(this->system, 0.375, endpoint_policy::exact);
        this->solver.solve(this->system, 0.5);
        EXPECT_EQ(this->solver.get_t(), 0.875);
        EXPECT_EQ(this->solver.get_nstep(), 4u);
        EXPECT_EQ(this->solver.get_neval(), 8u);
    }

    TYPED_TEST(OdeFixedTest, RejectsInvalidTimestep)
    {
        using Limits = std::numeric_limits<TypeParam>;
        for (auto value : {TypeParam{0}, TypeParam{-1}, Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW(this->solver.step(this->system, value), std::invalid_argument);
        }
        EXPECT_EQ(this->solver.get_t(), 0);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeFixedTest, RejectsInvalidDuration)
    {
        using Limits = std::numeric_limits<TypeParam>;
        for (auto value : {TypeParam{0}, TypeParam{-1}, Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW(this->solver.solve(this->system, value), std::invalid_argument);
        }
        EXPECT_EQ(this->solver.get_t(), 0);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeFixedTest, RejectsTimeOverflow)
    {
        constexpr auto limit = std::numeric_limits<TypeParam>::max();
        this->solver.reset(limit, this->initial);
        EXPECT_THROW(this->solver.solve(this->system, limit), std::range_error);
        EXPECT_THROW(this->solver.step(this->system, limit), std::range_error);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeFixedTest, RejectsTimeStagnation)
    {
        this->solver.reset(1, this->initial);
        constexpr auto tiny = std::numeric_limits<TypeParam>::epsilon() / 4;
        EXPECT_THROW(this->solver.solve(this->system, tiny), std::range_error);
        EXPECT_THROW(this->solver.step(this->system, tiny), std::range_error);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeFixedTest, AvoidsExtraFractionalStep)
    {
        this->solver.set_dt(static_cast<TypeParam>(0.1));
        this->solver.solve(this->system, 1, endpoint_policy::exact);
        constexpr auto tolerance = 16 * std::numeric_limits<TypeParam>::epsilon();
        EXPECT_NEAR(this->solver.get_t(), 1, tolerance);
        EXPECT_EQ(this->solver.get_nstep(), 10u);
    }

    TYPED_TEST(OdeFixedTest, PeriodicIntegrityChecks)
    {
        /* Direct steps isolate the periodic check from pre-solve validation. */
        this->initial.pos.z[0] = std::numeric_limits<TypeParam>::infinity();
        this->solver.reset(0, this->initial);
        this->solver.set_icheck(2);
        EXPECT_NO_THROW(this->solver.step(this->system));
        EXPECT_THROW(this->solver.step(this->system), std::runtime_error);
        EXPECT_EQ(this->solver.get_nstep(), 2u);
    }

    TYPED_TEST(OdeFixedTest, DisabledIntegrityChecks)
    {
        this->initial.pos.z[0] = std::numeric_limits<TypeParam>::infinity();
        this->solver.reset(0, this->initial);
        this->solver.set_icheck(0);
        EXPECT_NO_THROW(this->solver.step(this->system));
        EXPECT_THROW(this->solver.solve_steps(this->system, 1), std::runtime_error);
    }
}
