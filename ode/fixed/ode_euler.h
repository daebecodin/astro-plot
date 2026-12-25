#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * Forward Euler uses the initial slope for both updates, r_next = r + h v and v_next = v + h a.
     * For smooth solutions the local error is O(h²) and the global error is O(h).
     */
    template<math::Real real = double>
    class OdeEuler : public OdeFixed<OdeEuler<real>, real>,
                     private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeEuler<real>, real>;

        friend Base;

        public:
            /** Require a positive, finite timestep. */
            explicit OdeEuler(real dt);

        private:
            /** Use one derivative evaluation at the start of the step. */
            void step_(OdeFunction<real> auto& function, real dt);
    };
}

#include "ode_euler.tpp"
