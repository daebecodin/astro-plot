/* Check synchronized Jacobi splitting against analytic motion and RK4. */
#include "ode/fixed/ode_whfast.h"
#include "ode/fixed/ode_rk_4.h"
#include "system/system.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <span>
#include <utility>

namespace
{
    using namespace astro;
    template<typename T>
    nbody::system<T> binary(T primary = T{0.5}, T secondary = T{0.5}, T G = 1)
    {
        particle::particle_batch<T> bodies(units::normalized(G));
        bodies.add({"A", primary, 0, {-0.5, 0, 0}, {0, -0.5, 0}});
        bodies.add({"B", secondary, 0, {0.5, 0, 0}, {0, 0.5, 0}});
        return nbody::system<T>(std::move(bodies));
    }

    template<typename T>
    class WHFastTest : public ::testing::Test
    {
        protected:
            const nbody::system<T> system = binary<T>();
            ode::ode_whfast<T> solver{T{0.25}};
            static constexpr double tolerance = 1e-10 + 256 * std::numeric_limits<T>::epsilon();

            void SetUp() override
            {
                solver.initialize(0, system.initial_state());
            }

            void check_orbit(double time)
            {
                const auto& [pos, vel] = solver.get_sol();
                EXPECT_NEAR(pos.x[1], 0.5 * std::cos(time), tolerance);
                EXPECT_NEAR(pos.y[1], 0.5 * std::sin(time), tolerance);
                EXPECT_NEAR(vel.x[1], -0.5 * std::sin(time), tolerance);
                EXPECT_NEAR(vel.y[1], 0.5 * std::cos(time), tolerance);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(WHFastTest, Scalars);

    TYPED_TEST(WHFastTest, KeplerMotionIsCountedOnceAndOutputIsSynchronized)
    {
        this->solver.step(this->system);
        this->check_orbit(0.25);
        this->solver.solve(this->system, 0.625, ode::endpoint_policy::exact);
        this->check_orbit(0.875);
        EXPECT_EQ(this->solver.get_t(), 0.875);
        EXPECT_EQ(this->solver.get_nstep(), 4u);
        EXPECT_EQ(this->solver.get_neval(), 4u);
    }

    TYPED_TEST(WHFastTest, InvalidPrimaryDoesNotPublishTrial)
    {
        const auto invalid = binary<TypeParam>(0, 1);
        EXPECT_THROW(this->solver.step(invalid), std::invalid_argument);
        EXPECT_EQ(this->solver.get_t(), 0);
        EXPECT_EQ(this->solver.get_nstep(), 0u);
        this->check_orbit(0);
        this->solver.step(this->system);
        this->check_orbit(0.25);
    }

    TYPED_TEST(WHFastTest, MasslessTracerAndMovingPrimary)
    {
        const auto system = binary<TypeParam>(1, 0);
        this->solver.step(system);
        const auto& [pos, vel] = this->solver.get_sol();
        EXPECT_NEAR(pos.y[0], -0.125, this->tolerance);
        EXPECT_NEAR(pos.y[1], std::sin(0.25) - 0.125, this->tolerance);
        EXPECT_NEAR(vel.x[1], -std::sin(0.25), this->tolerance);
        EXPECT_NEAR(vel.y[0], -0.5, this->tolerance);
    }

    TYPED_TEST(WHFastTest, ResetToSingleBodyAndRejectWrongMassCount)
    {
        particle::particle_batch<TypeParam> batch;
        batch.add({"Single", 1, 0, {1, 2, 3}, {2, 0, 0}});
        const nbody::system<TypeParam> single(std::move(batch));
        this->solver.step(this->system);
        EXPECT_THROW(this->solver.step(single), std::invalid_argument);
        this->solver.reset(0, single.initial_state());
        this->solver.step(single);
        EXPECT_EQ(this->solver.get_sol().pos.x[0], 1.5);
    }

    nbody::system<> triple()
    {
        particle::particle_batch<> bodies(units::normalized());
        bodies.add({"Star", 1});
        bodies.add({"Inner", 0.02, 0, {1, 0, 0}, {0, 1, 0}});
        bodies.add({"Outer", 0.01, 0, {0, 2, 0.1}, {-0.7, 0, 0}});
        return nbody::system<>(std::move(bodies));
    }

    template<typename Solver>
    ode::state<double> integrate(const nbody::system<>& system, std::size_t steps)
    {
        Solver solver(1.0 / steps);
        solver.initialize(0, system.initial_state());
        solver.solve_steps(system, steps);
        return solver.get_sol();
    }

    double error(const ode::state<double>& a, const ode::state<double>& b)
    {
        double sum = 0;
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            sum += math::vec::distance(a.pos.at(i), b.pos.at(i));
            sum += math::vec::distance(a.vel.at(i), b.vel.at(i));
        }
        return sum;
    }

    TEST(whfast, ThreeBodyErrorFallsAtSecondOrder)
    {
        const auto system = triple();
        const auto reference = integrate<ode::ode_rk4<>>(system, 2048);
        const double coarse = error(integrate<ode::ode_whfast<>>(system, 16), reference);
        const double fine = error(integrate<ode::ode_whfast<>>(system, 32), reference);
        EXPECT_NEAR(coarse / fine, 4, 0.05);
        EXPECT_LT(fine, 1e-4);
    }

    TEST(whfast, RebuildsParametersWhenMassesOrGravityChange)
    {
        ode::ode_whfast<> solver(0.125);
        for (const auto& system : {binary<double>(), binary<double>(1, 0), binary<double>(1, 0, 2)})
        {
            solver.reset(0, system.initial_state());
            solver.solve_steps(system, 8);
            EXPECT_LT(error(solver.get_sol(), integrate<ode::ode_whfast<>>(system, 8)), 1e-12);
        }
    }

    /** Total Newtonian energy for the unsoftened test system with G = 1. */
    double energy(const ode::state<double>& state, std::span<const double> mass)
    {
        const auto& [pos, vel] = state;
        double total = 0;
        for (std::size_t i = 0; i < mass.size(); ++i)
        {
            total += 0.5 * mass[i] * math::vec::squared_magnitude(vel.at(i));
            for (std::size_t j = 0; j < i; ++j)
                total -= mass[i] * mass[j] / math::vec::distance(pos.at(i), pos.at(j));
        }
        return total;
    }

    double angular_z(const ode::state<double>& state, std::span<const double> mass)
    {
        double total = 0;
        for (std::size_t i = 0; i < mass.size(); ++i)
            total += mass[i] * math::vec::cross(state.pos.at(i), state.vel.at(i)).z;
        return total;
    }

    void check_energy(ode::ode_whfast<>& solver, const nbody::system<>& system)
    {
        const auto masses = system.particles().masses();
        const double initial = energy(solver.get_sol(), masses);
        for (int i = 0; i < 4096; ++i)
        {
            solver.step(system);
            ASSERT_NEAR(energy(solver.get_sol(), masses), initial, 1e-6);
        }
    }

    TEST(whfast, EnergyRemainsBoundedAndAngularMomentumIsConserved)
    {
        const auto system = triple();
        const auto masses = system.particles().masses();
        ode::ode_whfast<> solver(0.02);
        solver.initialize(0, system.initial_state());
        ASSERT_NO_FATAL_FAILURE(check_energy(solver, system));
        EXPECT_NEAR(angular_z(solver.get_sol(), masses), angular_z(system.initial_state(), masses), 1e-11);
    }

    struct FailingSystem : nbody::system<>
    {
        explicit FailingSystem(nbody::system<> source) : nbody::system<>(std::move(source)) {}

        void operator()(double t, const ode::state<double>&, ode::derivative<double>&) const
        {
            EXPECT_EQ(t, 0.125);
            throw std::runtime_error("Midpoint evaluation failed");
        }
    };

    TEST(whfast, CallbackFailurePreservesSynchronizedState)
    {
        const FailingSystem system(triple());
        ode::ode_whfast<> solver(0.25);
        solver.initialize(0, system.initial_state());
        EXPECT_THROW(solver.step(system), std::runtime_error);
        EXPECT_EQ(error(solver.get_sol(), system.initial_state()), 0);
        EXPECT_EQ(solver.get_t(), 0);
        EXPECT_EQ(solver.get_neval(), 0u);
    }
}
