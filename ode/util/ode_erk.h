#pragma once

#include "ode/core/ode_state.h"

namespace astro::ode
{
    /** Reusable intermediate state for explicit Runge–Kutta stages. */
    template<math::floating_point real>
    class ode_erk
    {
        protected:
            /** Temporary positions and velocities for all particles. */
            state<real> trial_;

            /** Form the stage state y_trial = y + scale × slope. */
            void prepare_trial(const state<real>& initial, const derivative<real>& slope,
                               real scale)
            {
                trial_ = initial;
                add_scaled(trial_, slope, scale);
            }
    };
}
