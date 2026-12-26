/** @file */
#pragma once

#include "math/concepts.h"
#include "ode_concepts.h"
#include "ode_state.h"
#include "ode_validation.h"
#include "math/numerical.h"

#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace astro::ode
{
    /**
     * Each solver owns its state, clock and counters. CRTP dispatches to the concrete integrator.
     */
    template<typename Integrator, math::floating_point real = double>
        class ode_base
        {

            public:
                /**
                 * Copy the state at finite time t and clear both counters. Field lengths must
                 * match.
                 * A failed copy preserves the previous solution. Pre-solve validation checks
                 * component values.
                 */
                void initialize(real t, const state<real>& initial_state);

                /**
                 * Restart with new initial conditions, retaining the name, method, timestep and
                 * check interval.
                 */
                void reset(real t, const state<real>& initial_state)
                {
                    initialize(t, initial_state);
                }

                /** User-assigned run name. */
                [[nodiscard]] const std::string& get_name() const noexcept { return name_; }

                /** Numerical method name. */
                [[nodiscard]] const std::string& get_method() const noexcept { return method_; }

                /** Current simulation time. */
                [[nodiscard]] real get_t() const noexcept { return t_; }

                /** Configured fixed step or next adaptive proposal. */
                [[nodiscard]] real get_dt() const noexcept { return dt_; }

                /** Last accepted timestep, or zero before the first accepted step. */
                [[nodiscard]] real get_last_dt() const noexcept { return last_dt_; }

                /** Borrow the live solution. Copy it to keep a snapshot across steps. */
                [[nodiscard]] const state<real>& get_sol() const noexcept { return sol_; }

                /** Number of particles in the current solution. */
                [[nodiscard]] std::size_t get_size() const noexcept { return sol_.size(); }

                /** Completed steps since the last initialization or reset. */
                [[nodiscard]] std::size_t get_nstep() const noexcept { return nstep_; }

                /** Derivative evaluations since the last initialization or reset. */
                [[nodiscard]] std::size_t get_neval() const noexcept { return neval_; }

                /** Steps between periodic checks, or zero if disabled. */
                [[nodiscard]] std::size_t get_icheck() const noexcept { return icheck_; }

                /** True after successful initialization or reset. */
                [[nodiscard]] bool is_initialized() const noexcept { return initialized_; }

                /** Rename the run without changing the method. */
                void set_name(std::string name) { name_ = std::move(name); }

                /** Reject invalid user input before changing the configured timestep. */
                void set_dt(real dt)
                {
                    check_timestep(integrator(), dt);
                    dt_ = dt;
                }

                /** Zero disables periodic checks. Pre-solve validation still runs. */
                void set_icheck(std::size_t icheck) noexcept
                { 
                    icheck_ = icheck; 
                }

                /** Count accepted steps only. Zero skips all checks. */
                void solve_steps(ode_function<real> auto& function, std::size_t steps)
                {
                    solve_steps(function, steps, [] {});
                }

                /** Notify the caller after each accepted step. */
                void solve_steps(ode_function<real> auto& function, std::size_t steps,
                                 step_observer auto&& accepted);

            protected:
                std::string name_;       /**< User-assigned solver name. */
                std::string method_;     /**< Numerical integration method. */
                real t_ {};              /**< Simulation time of the current solution. */
                real dt_ {};             /**< Current positive, finite timestep. */
                real last_dt_ {};        /**< Actual step after retries or endpoint clipping. */
                state<real> sol_;        /**< Solver-owned positions and velocities. */
                std::size_t nstep_ {};   /**< Completed integration steps. */
                std::size_t neval_ {};   /**< Derivative evaluations. */
                std::size_t icheck_ {100}; /**< Periodic check interval in steps. */
                bool initialized_ {false}; /**< Whether initial conditions have been loaded. */

                /** Set the run name, method and positive, finite timestep before initialization. */
                ode_base(std::string name, std::string method, real dt);

                /** Evaluate at a possibly intermediate state and count only successful calls. */
                void evaluate(ode_function<real> auto& function, real t, const state<real>& state,
                              derivative<real>& out);

                /** The enclosing object must be a live instance of Integrator. */
                [[nodiscard]] Integrator& integrator() noexcept
                {
                    return static_cast<Integrator&>(*this);
                }

                /** Read-only access to the same concrete integrator. */
                [[nodiscard]] const Integrator& integrator() const noexcept
                {
                    return static_cast<const Integrator&>(*this);
                }

        };
}

#include "ode_base.tpp"
