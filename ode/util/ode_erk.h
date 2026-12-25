#pragma once

#include "ode/core/ode_state.h"

namespace ode
{
    /** Reusable intermediate state for explicit Runge–Kutta stages. */
    template<math::Real real>
    class OdeERK
    {
        protected:
            /** Temporary positions and velocities for all particles. */
            State<real> trial_;

            /** Form the stage state y_trial = y + scale × slope. */
            void prepare_trial(const State<real>& initial, const Derivative<real>& slope, real scale)
            {
                trial_ = initial;
                add_scaled(trial_, slope, scale);
            }
    };
}
