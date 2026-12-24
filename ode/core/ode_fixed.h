#pragma once

#include "ode_base.h"

namespace ode
{
    // Implemented from: https://rebound.hanno-rein.de/ipython_examples/WHFast/
    /** @brief Select how a fixed-step solve handles its last timestep. */
    enum class EndpointPolicy
    {
        Exact,            ///< Allow a shorter final step to reach the target within roundoff.
        FixedStepNearest, ///< Choose the closest full-step time, favoring the earlier time on ties.
        FixedStepBefore,  ///< Stop at the last full-step time at or before the target.
        FixedStepAfter,   ///< Stop at the first full-step time at or after the target.
        FixedStep = FixedStepNearest ///< Default fixed-step behavior.
    };

    /** @brief Base for solvers that advance the solution using a prescribed timestep. */
    template<typename Integrator, math::Real real = double>
    class OdeFixed : public OdeBase<Integrator, real>
    {
        public:
            /**
             * @brief Advance one step using the configured timestep.
             * @param function Callable providing the derivatives.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void step(Function& function);

            /**
             * @brief Advance one step without changing the configured timestep.
             * @param function Callable providing the derivatives.
             * @param dt Positive, finite timestep for this step only.
             * @throws std::logic_error If the solver is uninitialized.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             * @throws std::range_error If time cannot advance to a finite value.
             * @note Periodic integrity checks run after time and step count advance.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void step(Function& function, real dt);

            /**
             * @brief Advance from the current time by a requested duration.
             * @param function Callable providing the derivatives.
             * @param duration Positive, finite duration in simulation time units.
             * @param policy Rule for selecting the final simulation time.
             * @note The default EndpointPolicy::FixedStepNearest can take zero steps
             * when the duration is shorter than half the configured timestep.
             * Ties favor the earlier time. Use EndpointPolicy::Exact to reach
             * the requested time within roundoff, allowing a shorter final step.
             * The configured timestep is preserved and counters accumulate.
             * @throws std::invalid_argument If the duration is non-positive or non-finite.
             * @throws std::logic_error If the solver is uninitialized or incorrectly configured.
             * @throws std::range_error If the target or a step cannot advance time finitely.
             * @throws std::runtime_error If a solution check finds a non-finite component.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void solve_fixed(Function& function, real duration,
                             EndpointPolicy policy = EndpointPolicy::FixedStepNearest);

            /**
             * @brief Advance by a given number of full steps from the current state.
             * @param function Callable providing the derivatives.
             * @param steps Number of steps at the configured timestep.
             * @note Zero steps skips validation and leaves the solver unchanged.
             * @throws std::logic_error If the solver is uninitialized or incorrectly configured.
             * @throws std::range_error If a step cannot advance time finitely.
             * @throws std::runtime_error If a solution check finds a non-finite component.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void solve_steps(Function& function, std::size_t steps);

        protected:
            using OdeBase<Integrator, real>::OdeBase;

        private:
            /**
             * @brief Advance toward an absolute target using the selected endpoint rule.
             * @param function Callable providing the derivatives.
             * @param tend Finite target simulation time.
             * @param policy Rule for selecting the final simulation time.
             * @pre The solver and target time have been validated.
             * @note Before and nearest may take zero steps. Only Exact can shorten a step.
             * The configured timestep is preserved for subsequent solves.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void solve_fixed_(Function& function, real tend, EndpointPolicy policy);

            /**
             * @brief Estimate roundoff in the simulation clock.
             * @return Time tolerance \f$100\epsilon (|t| + |\Delta t|)\f$,
             * where \f$\epsilon\f$ is machine epsilon for the solver scalar.
             */
            [[nodiscard]] real roundoff_tolerance() const noexcept;

            /**
             * @brief Check whether the clock has reached the endpoint after a step.
             * @param tend Finite target time.
             * @return True for an exact match or a residual within roundoff.
             * @note When the tolerance reaches half a timestep, require equality
             * so a large absolute time cannot mask a full remaining step.
             * @pre Check for overshoot separately when preserving fixed steps.
             */
            [[nodiscard]] bool solve_done(real tend) const noexcept;
    };
}

#include "ode_fixed.tpp"
