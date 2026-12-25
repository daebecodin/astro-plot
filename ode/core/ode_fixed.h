#pragma once

#include "ode_base.h"

#include <type_traits>

namespace ode
{
    /* Implemented from: https://rebound.hanno-rein.de/ipython_examples/WHFast/ */
    /** Choose how a duration-based solve handles the last step. */
    enum class EndpointPolicy
    {
        Exact,            /**< Allow a shorter final step to reach the target within roundoff. */
        FixedStepNearest, /**< Choose the closest full-step time, favoring the earlier time on ties. */
        FixedStepBefore,  /**< Stop at the last full-step time at or before the target. */
        FixedStepAfter,   /**< Stop at the first full-step time at or after the target. */
        FixedStep = FixedStepNearest /**< Default fixed-step behavior. */
    };

    /** Advance with a prescribed timestep. */
    template<typename Integrator, math::Real real = double>
    class OdeFixed : public OdeBase<Integrator, real>
    {
        public:
            /** Advance one step using the configured timestep. */
            void step(OdeFunction<real> auto& function) { step(function, this->dt_); }

            /**
             * Use a positive, finite dt for this step only. Time must advance finitely.
             * Periodic checks run after the clock and step counter advance.
             */
            void step(OdeFunction<real> auto& function, real dt);

            /**
             * Advance by a positive, finite duration without changing the configured dt.
             * Nearest can take zero steps and breaks ties toward the earlier time.
             * Exact may shorten the final step. Counters accumulate across solves.
             */
            void solve(OdeFunction<real> auto& function, real duration,
                       EndpointPolicy policy = EndpointPolicy::FixedStepNearest);

            /** Notify the caller after each accepted step, including a shortened final step. */
            void solve(OdeFunction<real> auto& function, real duration,
                       StepObserver auto&& accepted,
                       EndpointPolicy policy = EndpointPolicy::FixedStepNearest);

        protected:
            using OdeBase<Integrator, real>::OdeBase;
    };
}

#include "ode_fixed.tpp"
