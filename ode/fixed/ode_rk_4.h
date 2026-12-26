#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace astro::ode
{
    /**
     * Classical RK4 advances position and velocity with y_next = y + h(k₁ + 2k₂ + 2k₃ + k₄) / 6.
     * A failed stage preserves state and time. Completed evaluations still count.
     */
    template<math::floating_point real = double>
    class ode_rk4 : public ode_fixed<ode_rk4<real>, real>,
                   private ode_rk<real, 4>,
                   private ode_erk<real>
    {
        using base_type = ode_fixed<ode_rk4<real>, real>;
        friend base_type;

        public:
            /** Require a positive, finite timestep. */
            explicit ode_rk4(real dt);

        private:
            template<typename Function>
            void stage(Function& function, const derivative<real>& previous, real offset,
                       derivative<real>& next);
            void combine(real dt);

            /** Evaluate four stages and publish the weighted solution. */
            void step_(ode_function<real> auto& function, real dt);
    };
}

#include "ode_rk_4.tpp"
