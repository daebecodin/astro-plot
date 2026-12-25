#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * Classical RK4 advances position and velocity with y_next = y + h(k₁ + 2k₂ + 2k₃ + k₄) / 6.
     * A failed stage preserves state and time. Completed evaluations still count.
     */
    template<math::Real real = double>
    class OdeRK4 : public OdeFixed<OdeRK4<real>, real>,
                   private OdeRK<real, 4>,
                   private OdeERK<real>
    {
        using Base = OdeFixed<OdeRK4<real>, real>;
        friend Base;

        public:
            /** Require a positive, finite timestep. */
            explicit OdeRK4(real dt);

        private:
            template<typename Function>
            void stage(Function& function, const Derivative<real>& previous, real offset, Derivative<real>& next);
            void combine(real dt);

            /** Evaluate four stages and publish the weighted solution. */
            void step_(OdeFunction<real> auto& function, real dt);
    };
}

#include "ode_rk_4.tpp"
