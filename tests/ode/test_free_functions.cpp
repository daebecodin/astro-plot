/* Check public operations found by argument-dependent lookup. */
#include "ode/fixed/ode_euler.h"
#include "test_system.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

namespace
{
    using namespace astro;
    template<typename real>
    class FreeFunctionsTest : public ::testing::Test
    {
        protected:
            void expect_valid_index(const ode::state<real>& state)
            {
                const auto& pos = state.pos;
                EXPECT_TRUE(valid_size(state));
                EXPECT_TRUE(valid_index(pos, 0));
                EXPECT_FALSE(valid_index(pos, 1));
            }

            void check_missing_coordinate(ode::state<real>& state)
            {
                auto& pos = state.pos;
                pos.z.clear();
                EXPECT_FALSE(equal_dimensions(pos));
                EXPECT_FALSE(valid_index(pos, 0));
                EXPECT_FALSE(valid_size(state));
                EXPECT_THROW(check_sol_integrity(state), std::logic_error);
            }

            void check_infinite_velocity(ode::state<real>& state)
            {
                state.pos.resize(1);
                state.vel.y[0] = std::numeric_limits<real>::infinity();
                EXPECT_TRUE(valid_size(state));
                EXPECT_THROW(check_sol_integrity(state), std::runtime_error);
            }

            void prepare_slope(ode::state<real>& state, ode::derivative<real>& slope)
            {
                state.resize(1);
                slope.resize(1);
                slope.drdt.x[0] = 3;
                slope.dvdt.z[0] = 4;
            }

            void check_invalid_slope(ode::state<real>& state, ode::derivative<real>& slope)
            {
                slope.dvdt.resize(2);
                EXPECT_FALSE(valid_size(slope));
                EXPECT_THROW(add_scaled(state, slope, 1), std::invalid_argument);
                EXPECT_EQ(state.pos.x[0], 6);
            }

            void initialize_solver(ode::ode_euler<real>& solver, const ode::testing::TestSystem<real>& system)
            {
                EXPECT_NO_THROW(solve_steps(solver, system, 0));
                EXPECT_THROW(solve(solver, system, 1), std::logic_error);

                ode::state<real> initial;
                initial.resize(1);
                initial.vel.x[0] = 2;
                solver.initialize(0, initial);
                solver.set_icheck(2);
            }

            void mix_solve_calls(ode::ode_euler<real>& solver, const ode::testing::TestSystem<real>& system)
            {
                solve(solver, system, 1);
                EXPECT_TRUE(should_check_integrity(solver));
                solve_steps(solver, system, 1);
                EXPECT_FALSE(should_check_integrity(solver));
                solver.solve_steps(system, 1);
                ode::solve(solver, system, 0.125, ode::endpoint_policy::exact);
            }

            void expect_final_state(const ode::ode_euler<real>& solver)
            {
                EXPECT_EQ(solver.get_t(), 1.625);
                EXPECT_EQ(solver.get_dt(), 0.25);
                EXPECT_EQ(solver.get_nstep(), 7u);
                EXPECT_EQ(solver.get_neval(), 7u);
                EXPECT_EQ(solver.get_sol().pos.x[0], 3.25);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(FreeFunctionsTest, Scalars);

    TYPED_TEST(FreeFunctionsTest, ChecksAllComponentLengthsBeforeReading)
    {
        ode::state<TypeParam> state;
        state.resize(1);
        this->expect_valid_index(state);
        this->check_missing_coordinate(state);

        this->check_infinite_velocity(state);
    }

    TYPED_TEST(FreeFunctionsTest, ScalarConversionUsesStoragePrecision)
    {
        ode::state<TypeParam> state;
        ode::derivative<TypeParam> slope;
        this->prepare_slope(state, slope);
        add_scaled(state, slope, 2);
        ode::add_scaled(state.vel, slope.dvdt, -0.5);
        EXPECT_EQ(state.pos.x[0], 6);
        EXPECT_EQ(state.vel.z[0], 6);
        this->check_invalid_slope(state, slope);
    }

    TYPED_TEST(FreeFunctionsTest, FreeAndMemberSolvesShareTheSameClockAndCounters)
    {
        ode::ode_euler<TypeParam> solver{TypeParam{0.25}};
        const ode::testing::TestSystem<TypeParam> system;
        this->initialize_solver(solver, system);
        this->mix_solve_calls(solver, system);
        this->expect_final_state(solver);
    }
}
