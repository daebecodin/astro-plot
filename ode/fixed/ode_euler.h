#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace astro::ode
{
    /**
     * Forward Euler uses the initial slope for both updates, r_next = r + h v and v_next = v + h a.
     * For smooth solutions the local error is O(h²) and the global error is O(h).
     */
    template<math::floating_point real = double>
    class ode_euler : public ode_fixed<ode_euler<real>, real>,
                     private ode_rk<real, 1>
    {
        using base_type = ode_fixed<ode_euler<real>, real>;

        friend base_type;

        public:
            /** Require a positive, finite timestep. */
            explicit ode_euler(real dt);

        private:
            /** Use one derivative evaluation at the start of the step. */
            void step_(ode_function<real> auto& function, real dt);
    };
}

#include "ode_euler.tpp"
