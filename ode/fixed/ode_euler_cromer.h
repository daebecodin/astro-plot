#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * Euler–Cromer kicks before drifting, v_next = v + h a and r_next = r + h v_next.
     * The drift uses the new velocity directly, so the initial drdt is unused.
     */
    template<math::Real real = double>
    class OdeEulerCromer : public OdeFixed<OdeEulerCromer<real>, real>,
                           private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeEulerCromer<real>, real>;
        friend Base;

        public:
            /** Require a positive, finite timestep. */
            explicit OdeEulerCromer(real dt);

        private:
            /** Update velocity before position. */
            void step_(OdeFunction<real> auto& function, real dt);
    };
}

#include "ode_euler_cromer.tpp"
