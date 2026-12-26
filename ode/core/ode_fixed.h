#pragma once

#include "ode_base.h"

#include <type_traits>

namespace astro::ode
{
    /* Implemented from: https://rebound.hanno-rein.de/ipython_examples/WHFast/ */
    /** Choose how a duration-based solve handles the last step. */
    enum class endpoint_policy
    {
        exact,              /**< Allow a shorter final step to reach the target within roundoff. */
        fixed_step_nearest, /**< Choose the closest full-step time, favoring the earlier time on ties. */
        fixed_step_before, /**< Stop at the last full-step time at or before the target. */
        fixed_step_after,  /**< Stop at the first full-step time at or after the target. */
        fixed_step = fixed_step_nearest /**< Default fixed-step behavior. */
    };

    /** Advance with a prescribed timestep. */
    template<typename Integrator, math::floating_point real = double>
    class ode_fixed : public ode_base<Integrator, real>
    {
        public:
            /** Advance one step using the configured timestep. */
            void step(ode_function<real> auto& function) { step(function, this->dt_); }

            /**
             * Use a positive, finite dt for this step only. Time must advance finitely.
             * Periodic checks run after the clock and step counter advance.
             */
            void step(ode_function<real> auto& function, real dt);

            /**
             * Advance by a positive, finite duration without changing the configured dt.
             * Nearest can take zero steps and breaks ties toward the earlier time.
             * Exact may shorten the final step. Counters accumulate across solves.
             */
            void solve(ode_function<real> auto& function, real duration,
                       endpoint_policy policy = endpoint_policy::fixed_step_nearest);

            /** Notify the caller after each accepted step, including a shortened final step. */
            void solve(ode_function<real> auto& function, real duration,
                       step_observer auto&& accepted,
                       endpoint_policy policy = endpoint_policy::fixed_step_nearest);

        protected:
            using ode_base<Integrator, real>::ode_base;
    };
}

#include "ode_fixed.tpp"
