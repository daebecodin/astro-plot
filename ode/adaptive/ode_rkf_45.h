#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/rkf_45.h"

namespace astro::ode
{
    /** Fehlberg 4(5) embedded Runge–Kutta pair. */
    template<math::floating_point real = double>
    class ode_rkf45 : public ode_embedded<ode_rkf45<real>, real>,
                     private ode_rk<real, 6>,
                     private ode_erk<real>
    {
        using base_type = ode_embedded<ode_rkf45<real>, real>;
        friend base_type;

        public:
            explicit ode_rkf45(real dt);

        private:
            using coefficient_type = coefficients::rkf45<real>;
    };
}

#include "ode_rkf_45.tpp"
