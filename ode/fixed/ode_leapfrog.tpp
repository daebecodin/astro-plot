#pragma once

#include "ode_leapfrog.h"
#include <utility>

namespace ode
{
    template<math::Real real>
    OdeLeapfrog<real>::OdeLeapfrog(real dt)
        : Base("Leapfrog", "Leapfrog", dt)
    {
    }

    namespace detail
    {
        /** The first half kick gives v_half = v + (dt/2) a. Drift by dt v_half. */
        template<math::Real real>
        void kick_and_drift(State<real>& state, const Derivative<real>& slope, real dt)
        {
            auto& [pos, vel] = state;
            add_scaled(vel, slope.dvdt, dt / real{2});
            add_scaled(pos, vel, dt);
        }
    }

    /** Work on a copy so a failed second evaluation leaves the initial state intact. */
    template<math::Real real>
    void OdeLeapfrog<real>::step_(OdeFunction<real> auto& function, real dt)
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
