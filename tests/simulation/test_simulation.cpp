#include "simulation/simulation.h"
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <limits>

namespace
{
    using Adaptive = ode::Adaptive<double>;
    static_assert(std::same_as<Adaptive::RKF45, ode::OdeRKF45<double>>);
    static_assert(std::same_as<Adaptive::RKF78, ode::OdeRKF78<double>>);
    static_assert(std::same_as<Adaptive::DoPri54, ode::OdeDoPri54<double>>);
    static_assert(std::same_as<Adaptive::Vern65, ode::OdeVern65<double>>);
    static_assert(std::same_as<Adaptive::GR15, ode::OdeGR15<double>>);

    template<math::Real real>
    class SimulationTest : public ::testing::Test
    {
        protected:
            std::shared_ptr<const nbody::System<real>> system;

            void SetUp() override
            {
                particle::ParticleBatch<real> bodies;
                bodies.add({"Probe", 0, 0, {1, 0, 0}, {0, 2, 0}});
                system = nbody::make_system(bodies);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(SimulationTest, Scalars);

    TYPED_TEST(SimulationTest, SharedSystemOutlivesCallerWithIndependentSolvers)
    {
        nbody::Simulation fixed(this->system, ode::OdeRK4<TypeParam>(0.25));
        nbody::Simulation adaptive(this->system, ode::OdeGR15<TypeParam>(0.25), 3);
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
        nbody::Simulation run(this->system, ode::OdeLeapfrog<TypeParam>(1));
        run.solve(0.25);
        EXPECT_EQ(run.time(), 0);
        run.solve(0.25, ode::EndpointPolicy::Exact);
        EXPECT_EQ(run.time(), 0.25);
        EXPECT_EQ(run.solver().get_dt(), 1);
    }

    TYPED_TEST(SimulationTest, ResetRestoresInitialProposalAndTime)
    {
        ode::OdeRKF45<TypeParam> solver(0.25);
        solver.set_dt_max(1);
        nbody::Simulation run(this->system, solver, 2);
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
        ode::OdeEuler<TypeParam> solver(1);
        const auto invalid = std::numeric_limits<TypeParam>::infinity();
        EXPECT_THROW((void)nbody::Simulation(this->system, solver, invalid), std::invalid_argument);
        this->system.reset();
        EXPECT_THROW((void)nbody::Simulation(this->system, solver), std::invalid_argument);
    }
}
