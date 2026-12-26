#pragma once

#include "ode_leapfrog.h"
#include <utility>

namespace astro::ode
{
    template<math::floating_point real>
    ode_leapfrog<real>::ode_leapfrog(real dt)
        : base_type("Leapfrog", "Leapfrog", dt)
    {
    }

    namespace detail
    {
        /** The first half kick gives v_half = v + (dt/2) a. Drift by dt v_half. */
        template<math::floating_point real>
        void kick_and_drift(state<real>& state, const derivative<real>& slope, real dt)
        {
            auto& [pos, vel] = state;
            add_scaled(vel, slope.dvdt, dt / real{2});
            add_scaled(pos, vel, dt);
        }
    }

    /** Work on a copy so a failed second evaluation leaves the initial state intact. */
    template<math::floating_point real>
    void ode_leapfrog<real>::step_(ode_function<real> auto& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;

        this->evaluate(function, this->t_, this->sol_, slope);
        trial_ = this->sol_;
        detail::kick_and_drift(trial_, slope, dt);

        /*
         * The positions are at t + dt but velocities are still at the half step.
         * The final kick therefore requires velocity-independent acceleration.
         */
        this->evaluate(function, this->t_ + dt, trial_, slope);
        add_scaled(trial_.vel, slope.dvdt, dt / real{2});
        std::swap(this->sol_, trial_);
    }
}
