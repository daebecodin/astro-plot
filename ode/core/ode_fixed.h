#pragma once

#include "ode_base.h"

#include <type_traits>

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
    };
}

#include "ode_fixed.tpp"
