#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace astro::ode
{
    /**
     * Euler–Cromer kicks before drifting, v_next = v + h a and r_next = r + h v_next.
     * The drift uses the new velocity directly, so the initial drdt is unused.
     */
    template<math::floating_point real = double>
    class ode_euler_cromer : public ode_fixed<ode_euler_cromer<real>, real>,
                           private ode_rk<real, 1>
    {
        using base_type = ode_fixed<ode_euler_cromer<real>, real>;
        friend base_type;

        public:
            /** Require a positive, finite timestep. */
            explicit ode_euler_cromer(real dt);

        private:
            /** Update velocity before position. */
            void step_(ode_function<real> auto& function, real dt);
    };
}

#include "ode_euler_cromer.tpp"
