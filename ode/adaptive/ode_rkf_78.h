#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/rkf_78.h"

namespace astro::ode
{
    /** Fehlberg 7(8) embedded Runge–Kutta pair. */
    template<math::floating_point real = double>
    class ode_rkf78 : public ode_embedded<ode_rkf78<real>, real>,
                     private ode_rk<real, 13>,
                     private ode_erk<real>
    {
        using base_type = ode_embedded<ode_rkf78<real>, real>;
        friend base_type;

        public:
            explicit ode_rkf78(real dt);

        private:
            using coefficient_type = coefficients::rkf78<real>;
    };
}

#include "ode_rkf_78.tpp"
