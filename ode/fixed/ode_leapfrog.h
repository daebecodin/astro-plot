#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace astro::ode
{
    /**
     * Second-order Leapfrog for velocity-independent acceleration. Only dvdt is used.
     * Kick by h/2, drift by h with the half-step velocity, then kick by h/2 at the new position.
     * A failed evaluation preserves state and time. Completed evaluations still count.
     */
    template<math::floating_point real = double>
    class ode_leapfrog : public ode_fixed<ode_leapfrog<real>, real>,
                        private ode_rk<real, 1>
    {
        using base_type = ode_fixed<ode_leapfrog<real>, real>;
        friend base_type;

        public:
            /** Require a positive, finite timestep. */
            explicit ode_leapfrog(real dt);

        private:
            /** Reuse the previous solution buffer after each successful step. */
            state<real> trial_;

            /** Publish the trial state only after the final kick. */
            void step_(ode_function<real> auto& function, real dt);
    };
}

#include "ode_leapfrog.tpp"
