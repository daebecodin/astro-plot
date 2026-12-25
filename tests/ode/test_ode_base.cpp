/** @file test_ode_base.cpp
 *  @brief Verify initialization, ownership, reset and validation.
 */
#include "test_integrator.h"
#include "test_system.h"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>

namespace
{
    using ode::testing::TestIntegrator;
    using ode::testing::TestSystem;

    using State = ode::State<double>;
    using Output = ode::Derivative<double>;
    static_assert(ode::OdeFunction<const TestSystem<double>, double>);
    static_assert(ode::OdeFunction<void(double, const State&, Output&), double>);
    static_assert(!ode::OdeFunction<void(double, State&, Output&), double>);
    static_assert(!ode::OdeFunction<int(double, const State&, Output&), double>);
    static_assert(!ode::OdeFunction<void(const State&, Output&), double>);

    /** @brief Start each case with two particles and an uninitialized solver. */
    template<typename real>
    class OdeBaseTest : public ::testing::Test
    {
        protected:
            TestIntegrator<real> solver{real{0.25}};
            const TestSystem<real> system{};
            ode::State<real> initial;

            void SetUp() override
            {
                initial.resize(2);
                auto& [initial_pos, initial_vel] = initial;
                initial_pos.x[0] = 1;
                initial_pos.x[1] = 2;
                initial_vel.y[0] = 3;
                initial_vel.y[1] = 4;
            }

            void reject_invalid_dimensions()
            {
                auto& [initial_pos, initial_vel] = initial;
                initial_vel.resize(1);
                EXPECT_THROW(solver.initialize(0, initial), std::invalid_argument);
                initial_vel.resize(2);
                initial_pos.z.clear();
                EXPECT_THROW(solver.reset(0, initial), std::invalid_argument);
            }
    };

    using ScalarTypes = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OdeBaseTest, ScalarTypes);

    TYPED_TEST(OdeBaseTest, DefaultConstructionState)
    {
        EXPECT_FALSE(this->solver.is_initialized());
        EXPECT_EQ(this->solver.get_method(), "TestIntegrator");
        EXPECT_EQ(this->solver.get_name(), "Test");
        EXPECT_EQ(this->solver.get_dt(), 0.25);
        EXPECT_EQ(this->solver.get_nstep(), 0u);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeBaseTest, Initialization)
    {
        this->solver.initialize(5, this->initial);
        EXPECT_TRUE(this->solver.is_initialized());
        EXPECT_EQ(this->solver.get_t(), 5);
        ASSERT_EQ(this->solver.get_size(), 2u);
        EXPECT_EQ(this->solver.get_sol().vel.y.at(1), 4);
    }

    TYPED_TEST(OdeBaseTest, OwnsIndependentState)
    {
        this->solver.initialize(0, this->initial);
        auto& [initial_pos, initial_vel] = this->initial;
        initial_pos.x[0] = 100;
        initial_vel.y[1] = 200;
        const auto& [sol_pos, sol_vel] = this->solver.get_sol();
        EXPECT_EQ(sol_pos.x.at(0), 1);
        EXPECT_EQ(sol_vel.y.at(1), 4);
    }

    TYPED_TEST(OdeBaseTest, IndependentSolvers)
    {
        TestIntegrator<TypeParam> other{0.5};
        this->solver.initialize(0, this->initial);
        other.initialize(0, this->initial);
        this->solver.step(this->system);
        EXPECT_EQ(other.get_t(), 0);
        EXPECT_EQ(other.get_neval(), 0u);
        EXPECT_NE(other.get_sol().pos.x.data(), this->solver.get_sol().pos.x.data());
    }

    TYPED_TEST(OdeBaseTest, ResetState)
    {
        this->solver.initialize(0, this->initial);
        this->solver.step(this->system);
        this->initial.pos.x[0] = 9;
        this->solver.reset(3, this->initial);
        EXPECT_EQ(this->solver.get_t(), 3);
        EXPECT_EQ(this->solver.get_sol().pos.x.at(0), 9);
    }

    TYPED_TEST(OdeBaseTest, ResetCounters)
    {
        this->solver.initialize(0, this->initial);
        this->solver.step(this->system);
        ASSERT_EQ(this->solver.get_neval(), 2u);
        this->solver.reset(0, this->initial);
        EXPECT_EQ(this->solver.get_neval(), 0u);
        EXPECT_EQ(this->solver.get_nstep(), 0u);
    }

    TYPED_TEST(OdeBaseTest, ResetPreservesSettings)
    {
        this->solver.initialize(0, this->initial);
        this->solver.set_dt(0.5);
        this->solver.set_icheck(3);
        this->solver.set_name("Orbit");
        this->solver.reset(0, this->initial);
        EXPECT_EQ(this->solver.get_dt(), 0.5);
        EXPECT_EQ(this->solver.get_icheck(), 3u);
        EXPECT_EQ(this->solver.get_name(), "Orbit");
    }

    TYPED_TEST(OdeBaseTest, RejectsInvalidDimensions)
    {
        this->solver.initialize(2, this->initial);
        this->reject_invalid_dimensions();
        EXPECT_EQ(this->solver.get_t(), 2);
        EXPECT_TRUE(this->solver.get_sol().valid_size());
    }

    TYPED_TEST(OdeBaseTest, RejectsNonFiniteTime)
    {
        using Limits = std::numeric_limits<TypeParam>;
        for (auto t : {Limits::infinity(), -Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW(this->solver.initialize(t, this->initial), std::invalid_argument);
        }
        EXPECT_FALSE(this->solver.is_initialized());
    }

    TYPED_TEST(OdeBaseTest, RejectsInvalidConfiguredTimestep)
    {
        using Limits = std::numeric_limits<TypeParam>;
        for (auto dt : {TypeParam{0}, TypeParam{-1}, Limits::infinity(), Limits::quiet_NaN()})
        {
            EXPECT_THROW((void)TestIntegrator<TypeParam>{dt}, std::invalid_argument);
            EXPECT_THROW(this->solver.set_dt(dt), std::invalid_argument);
        }
        EXPECT_EQ(this->solver.get_dt(), 0.25);
    }

    TYPED_TEST(OdeBaseTest, RejectsNonFiniteSolution)
    {
        this->initial.vel.z[1] = std::numeric_limits<TypeParam>::quiet_NaN();
        this->solver.initialize(0, this->initial);
        this->solver.set_icheck(0);
        EXPECT_THROW(this->solver.solve_fixed(this->system, 1), std::runtime_error);
        EXPECT_THROW(this->solver.solve_steps(this->system, 1), std::runtime_error);
        EXPECT_EQ(this->solver.get_neval(), 0u);
    }

    TYPED_TEST(OdeBaseTest, RejectsUninitializedSolve)
    {
        EXPECT_THROW(this->solver.step(this->system), std::logic_error);
        EXPECT_THROW(this->solver.solve_steps(this->system, 1), std::logic_error);
        EXPECT_THROW(this->solver.solve_fixed(this->system, 1), std::logic_error);
    }
}
