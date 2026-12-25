#pragma once

#include "ode/core/ode_state.h"

namespace ode
{
    /**
     * @brief Reusable intermediate state for explicit Runge–Kutta methods.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real>
    class OdeERK
    {
        protected:
            /// Temporary positions and velocities for all particles.
            State<real> trial_;

            /**
             * @brief Form \f$y_{\mathrm{trial}} = y_n + \alpha k_i\f$.
             * @param initial Solution at the start of the step.
             * @param slope Stage derivative.
             * @param scale Timestep multiplied by the stage coefficient.
             */
            void prepare_trial(const State<real>& initial, const Derivative<real>& slope, real scale)
            {
                trial_ = initial;
                add_scaled(trial_, slope, scale);
            }
    };
}
