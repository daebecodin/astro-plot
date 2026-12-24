/**
 * @file ode_base.h
 * @brief Shared state, timing and validation for fixed and adaptive ODE solvers.
 *
 * Each solver owns its evolving solution. Solvers initialized from the same
 * particle state can advance independently without changing the caller's data.
 *
 * @note Accessors and predicates use `[[nodiscard]]` so the compiler can warn
 * when a caller discards the result. These calls have no side effects, so
 * ignoring a returned value usually indicates a missed assignment or check.
 */
#pragma once

#include "math/concepts.h"
#include "ode_state.h"
#include "math/numerical.h"

#include <concepts>
#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace ode
{
    /**
     * @brief Checks whether a callable can evaluate the equations of motion.
     * @tparam Function Callable accepting time, state and derivative storage.
     * @tparam real Floating-point type for time and particle data.
     *
     * The solver supplies a read-only state and reuses the output storage.
     * Each evaluation must overwrite every drdt and dvdt component, including zeros.
     */
    template<typename Function, typename real>
    concept OdeFunction = math::Real<real> &&
        requires(Function& function, real t,
                 const State<real>& state, Derivative<real>& out)
        {
            { function(t, state, out) } -> std::same_as<void>;
        };

    /**
     * @brief Manages the current solution and bookkeeping for one integrator.
     * @tparam Integrator Concrete solver that inherits from this specialization.
     * @tparam real Floating-point type for time and particle data.
     *
     * The concrete solver passes its own type through the inheritance chain
     * using the curiously recurring template pattern (CRTP). This lets shared
     * solver code call method-specific operations through integrator() at
     * compile time without virtual dispatch.
     */
    template<typename Integrator, math::Real real = double>
        class OdeBase
        {

            public:
                /**
                 * @brief Copy the initial state, set the time and clear both counters.
                 * @param t Finite starting time.
                 * @param initial_state Particle positions and velocities with matching dimensions.
                 * @throws std::invalid_argument If the time is non-finite or array lengths differ.
                 * @throws std::bad_alloc If copying the state runs out of memory.
                 *
                 * The copy is made in temporary storage before replacing the solution,
                 * preserving the previous state if allocation fails. Particle values
                 * are checked for finiteness by check_pre_solve().
                 */
                void initialize(real t, const State<real>& initial_state);

                /**
                 * @brief Restart from the supplied conditions using initialize().
                 * @param t New starting time.
                 * @param initial_state State to copy into the solver.
                 * @throws std::invalid_argument If the time is non-finite or array lengths differ.
                 * @throws std::bad_alloc If the state copy cannot be allocated.
                 *
                 * The solver keeps its name, method, timestep and integrity check interval.
                 */
                void reset(real t, const State<real>& initial_state);

                /// @return A reference to the solver's user-assigned name.
                [[nodiscard]] const std::string& get_name() const noexcept { return name_; }

                /// @return A reference to the integration method's name.
                [[nodiscard]] const std::string& get_method() const noexcept { return method_; }

                /// @return Current simulation time.
                [[nodiscard]] real get_t() const noexcept { return t_; }

                /// @return Current timestep.
                [[nodiscard]] real get_dt() const noexcept { return dt_; }

                /**
                 * @return A read-only reference to the solver's current state.
                 * The reference reflects subsequent changes and expires when the
                 * solver is destroyed. Copy the state to retain a snapshot.
                 */
                [[nodiscard]] const State<real>& get_sol() const noexcept { return sol_; }

                /// @return Number of particles in the current solution.
                [[nodiscard]] std::size_t get_size() const noexcept { return sol_.size(); }

                /// @return Completed steps since the last initialization or reset.
                [[nodiscard]] std::size_t get_nstep() const noexcept { return nstep_; }

                /// @return Derivative evaluations since the last initialization or reset.
                [[nodiscard]] std::size_t get_neval() const noexcept { return neval_; }

                /// @return Steps between periodic checks, or zero if disabled.
                [[nodiscard]] std::size_t get_icheck() const noexcept { return icheck_; }

                /// @return True after successful initialization or reset.
                [[nodiscard]] bool is_initialized() const noexcept { return initialized_; }

                /// @param name New solver name, independent of the method name.
                void set_name(std::string name) { name_ = std::move(name); }

                /**
                 * @brief Update the timestep after validation.
                 * @param dt Proposed timestep.
                 * @throws std::invalid_argument If dt is non-positive or non-finite.
                 */
                void set_dt(real dt) 
                {
                    const bool dt_valid = math::numeric::positive_finite(dt);
                    if (!(dt_valid))
                    {
                        throw std::invalid_argument("Timestep must be positive and finite");
                    }
                    dt_ = dt; 
                }

                /**
                 * @brief Set the interval for periodic solution checks.
                 * @param icheck Steps between checks. Zero disables periodic checks
                 * while leaving pre-solve validation enabled.
                 */
                void set_icheck(std::size_t icheck) noexcept
                { 
                    icheck_ = icheck; 
                }

            protected:
                std::string name_;       ///< User-assigned solver name.
                std::string method_;     ///< Numerical integration method.
                real t_ {};              ///< Simulation time of the current solution.
                real dt_ {};             ///< Current positive, finite timestep.
                State<real> sol_;        ///< Solver-owned positions and velocities.
                std::size_t nstep_ {};   ///< Completed integration steps.
                std::size_t neval_ {};   ///< Derivative evaluations.
                std::size_t icheck_ {100}; ///< Periodic check interval in steps.
                bool initialized_ {false}; ///< Whether initial conditions have been loaded.

                /**
                 * @brief Configure the solver before loading initial conditions.
                 * @param name User-assigned solver name.
                 * @param method Name of the numerical method.
                 * @param dt Initial timestep.
                 * @throws std::invalid_argument If dt is non-positive or non-finite.
                 */
                OdeBase(std::string name, std::string method, real dt);

                /**
                 * @brief Evaluate the equations of motion and count successful evaluations.
                 * @param function Callable providing the equations of motion.
                 * @param t Time at which to evaluate the derivatives.
                 * @param state Input state, which may be an intermediate stage.
                 * @param out Preallocated derivative storage.
                 */
                template<typename Function>
                    requires OdeFunction<Function, real>
                void evaluate(Function& function, real t, const State<real>& state,
                              Derivative<real>& out);

                /**
                 * @brief Determine whether a periodic integrity check is due.
                 * @return True when checks are enabled and the step count is an
                 * exact multiple of the interval, including step zero.
                 *
                 * Logical AND short-circuits when the interval is zero, so the
                 * remainder expression is skipped to avoid modulo by zero.
                 */
                [[nodiscard]] bool should_check_integrity() const noexcept;

                /**
                 * @brief Verify array lengths and every position and velocity component.
                 * @throws std::logic_error If the component arrays differ in length.
                 * @throws std::runtime_error If any component is non-finite.
                 */
                void check_sol_integrity() const;

                /**
                 * @brief Check initialization, configured timestep and starting state.
                 * @throws std::logic_error If uninitialized or the timestep or array sizes are invalid.
                 * @throws std::runtime_error If any solution component is non-finite.
                 */
                void check_pre_solve() const;

                /**
                 * @brief Validate the solver and solution before integration.
                 * @param duration Requested amount of simulation time to advance.
                 * @throws std::logic_error If the solver is uninitialized, the timestep
                 * is invalid or the solution arrays differ in length.
                 * @throws std::invalid_argument If duration is non-positive or non-finite.
                 * @throws std::runtime_error If any solution component is non-finite.
                 */
                void check_pre_solve(real duration) const;

                /**
                 * @brief Access the concrete solver through a CRTP downcast.
                 * @pre This base subobject must belong to a live Integrator object.
                 * @return A mutable reference to that same solver.
                 *
                 * The template supplies the target type. The static_cast performs
                 * no runtime type check, so violating the precondition causes
                 * undefined behavior.
                 */
                [[nodiscard]] Integrator& integrator() noexcept;

                /**
                 * @brief Access the concrete solver from a const member function.
                 * @pre This base subobject must belong to a live Integrator object.
                 * @return A read-only reference to that same solver.
                 */
                [[nodiscard]] const Integrator& integrator() const noexcept;

        };
}

#include "ode_base.tpp"
