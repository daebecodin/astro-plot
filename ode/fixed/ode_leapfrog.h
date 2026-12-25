#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * Second-order Leapfrog for velocity-independent acceleration. Only dvdt is used.
     * Kick by h/2, drift by h with the half-step velocity, then kick by h/2 at the new position.
     * A failed evaluation preserves state and time. Completed evaluations still count.
     */
    template<math::Real real = double>
    class OdeLeapfrog : public OdeFixed<OdeLeapfrog<real>, real>,
                        private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeLeapfrog<real>, real>;
        friend Base;

        public:
            /** Require a positive, finite timestep. */
            explicit OdeLeapfrog(real dt);

        private:
            /** Reuse the previous solution buffer after each successful step. */
            State<real> trial_;

            /** Publish the trial state only after the final kick. */
            void step_(OdeFunction<real> auto& function, real dt);
    };
}

#include "ode_leapfrog.tpp"
