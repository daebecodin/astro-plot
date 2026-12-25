#pragma once

#include "ode/core/ode_fixed.h"
#include "system/system.h"

#include <concepts>
#include <cstddef>
#include <memory>
#include <type_traits>

namespace nbody
{
    /** Share initial conditions and gravity settings. Each run owns its solver and clock. */
    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    class Simulation
    {
        public:
            /** Start from the system's initial state using the supplied solver settings. */
            Simulation(std::shared_ptr<const System<real>> system, Solver solver,
                       std::type_identity_t<real> t0 = 0);

            void step() { solver_.step(*system_); }
            void step(real dt) { solver_.step(*system_, dt); }
            void solve_steps(std::size_t steps) { solver_.solve_steps(*system_, steps); }
            void solve(real duration) { solver_.solve(*system_, duration); }

            /** Fixed methods can choose how to handle a partial final step. */
            void solve(real duration, ode::EndpointPolicy policy)
                requires std::derived_from<Solver, ode::OdeFixed<Solver, real>>
            {
                solver_.solve(*system_, duration, policy);
            }

            /** Restore the starting time, initial timestep and particles, and clear counters. */
            void reset();

            /** Borrow the live solution. Copy it to retain a snapshot across steps. */
            [[nodiscard]] const ode::State<real>& state() const noexcept { return solver_.get_sol(); }
            [[nodiscard]] real time() const noexcept { return solver_.get_t(); }
            [[nodiscard]] const System<real>& system() const noexcept { return *system_; }
            [[nodiscard]] const Solver& solver() const noexcept { return solver_; }

        private:
            std::shared_ptr<const System<real>> system_;
            Solver solver_;
            real initial_time_;
            real initial_dt_;
    };
}

#include "simulation.tpp"
