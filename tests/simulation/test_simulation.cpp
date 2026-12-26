#include "simulation/simulation.h"
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <limits>

namespace
{
    using namespace astro;
    using adaptive_type = ode::adaptive<double>;
    static_assert(std::same_as<adaptive_type::rkf45, ode::ode_rkf45<double>>);
    static_assert(std::same_as<adaptive_type::rkf78, ode::ode_rkf78<double>>);
    static_assert(std::same_as<adaptive_type::dopri54, ode::ode_dopri54<double>>);
    static_assert(std::same_as<adaptive_type::vern65, ode::ode_vern65<double>>);
    static_assert(std::same_as<adaptive_type::gr15, ode::ode_gr15<double>>);

    template<math::floating_point real>
    class SimulationTest : public ::testing::Test
    {
        protected:
            std::shared_ptr<const nbody::system<real>> system;

            void SetUp() override
            {
                particle::particle_batch<real> bodies;
                bodies.add({"Probe", 0, 0, {1, 0, 0}, {0, 2, 0}});
                system = nbody::make_system(bodies);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(SimulationTest, Scalars);

    TYPED_TEST(SimulationTest, BarnesHutUsesCurrentStageAndIndependentWorkspaces)
    {
        using real = TypeParam;
        particle::particle_batch<real> bodies(units::normalized());
        for (int i = -4; i <= 4; ++i)
            bodies.add({"mass", 1, 0, {static_cast<real>(i), 0, 0}, {}});
        bodies.add({"tracer", 0, 0, {32, 0, 0}, {}});
        auto system = nbody::make_system(bodies, {.gravity = nbody::gravity_solver::barnes_hut});
        nbody::simulation first(system, ode::ode_euler<real>(0.125));
        first.step();
        EXPECT_EQ(first.state().vel.x.back(), -9.0 / 8192);

        nbody::simulation rk(system, ode::ode_rk4<real>(0.125));
        ode::ode_rk4<real> standalone(0.125);
        standalone.initialize(0, system->initial_state());
        standalone.solve_steps(*system, 3);
        rk.step();
        first.solve_steps(2);
        rk.solve_steps(2);
        EXPECT_EQ(rk.state().pos.x, standalone.get_sol().pos.x);
        EXPECT_EQ(rk.state().vel.x, standalone.get_sol().vel.x);
    }

    TYPED_TEST(SimulationTest, InvalidTreeSettingsLeaveParticlesIntact)
    {
        using real = TypeParam;
        particle::particle_batch<real> bodies;
        bodies.add({"mass", 1, 0, {}, {}});
        nbody::system_options<real> config{.gravity = nbody::gravity_solver::barnes_hut,
                                         .opening_angle = -1};
        EXPECT_THROW((void)nbody::make_system(bodies, config), std::invalid_argument);
        EXPECT_EQ(bodies.size(), 1u);
    }

    TYPED_TEST(SimulationTest, SharedSystemOutlivesCallerWithIndependentSolvers)
    {
        nbody::simulation fixed(this->system, ode::ode_rk4<TypeParam>(0.25));
        nbody::simulation adaptive(this->system, ode::ode_gr15<TypeParam>(0.25), 3);
        this->system.reset();
        EXPECT_EQ(&fixed.system(), &adaptive.system());
        EXPECT_EQ(&fixed.state(), &fixed.solver().get_sol());
        fixed.step();
        fixed.step(0.125);
        fixed.solve_steps(2);
        EXPECT_EQ(fixed.time(), 0.875);
        EXPECT_NEAR(fixed.state().pos.y[0], 1.75, 1e-6);
        EXPECT_EQ(adaptive.time(), 3);
        EXPECT_EQ(adaptive.state().pos.y[0], 0);
        adaptive.solve(1);
        EXPECT_EQ(adaptive.time(), 4);
        EXPECT_EQ(adaptive.state().pos.y[0], 2);
        EXPECT_EQ(fixed.system().initial_state().pos.y[0], 0);
    }

    TYPED_TEST(SimulationTest, FixedEndpointPolicyIsPreserved)
    {
        nbody::simulation run(this->system, ode::ode_leapfrog<TypeParam>(1));
        run.solve(0.25);
        EXPECT_EQ(run.time(), 0);
        run.solve(0.25, ode::endpoint_policy::exact);
        EXPECT_EQ(run.time(), 0.25);
        EXPECT_EQ(run.solver().get_dt(), 1);
    }

    TYPED_TEST(SimulationTest, ResetRestoresInitialProposalAndTime)
    {
        ode::ode_rkf45<TypeParam> solver(0.25);
        solver.set_dt_max(1);
        nbody::simulation run(this->system, solver, 2);
        run.step();
        EXPECT_GT(run.solver().get_dt(), 0.25);
        run.reset();
        EXPECT_EQ(run.solver().get_dt(), 0.25);
        EXPECT_EQ(run.solver().get_dt_max(), 1);
        EXPECT_EQ(run.time(), 2);
        EXPECT_EQ(run.state().pos.y[0], 0);
        EXPECT_EQ(run.solver().get_neval(), 0u);
        EXPECT_EQ(run.solver().get_nreject(), 0u);
        EXPECT_EQ(run.solver().get_nstep(), 0u);
    }

    TYPED_TEST(SimulationTest, RejectsMissingSystemAndInvalidTime)
    {
        ode::ode_euler<TypeParam> solver(1);
        const auto invalid = std::numeric_limits<TypeParam>::infinity();
        EXPECT_THROW((void)nbody::simulation(this->system, solver, invalid), std::invalid_argument);
        this->system.reset();
        EXPECT_THROW((void)nbody::simulation(this->system, solver), std::invalid_argument);
    }
}
