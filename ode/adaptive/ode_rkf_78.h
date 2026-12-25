#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/rkf_78.h"

namespace ode
{
    /** Fehlberg 7(8) embedded Runge–Kutta pair. */
    template<math::Real real = double>
    class OdeRKF78 : public OdeEmbedded<OdeRKF78<real>, real>,
                     private OdeRK<real, 13>,
                     private OdeERK<real>
    {
        using Base = OdeEmbedded<OdeRKF78<real>, real>;
        friend Base;

        public:
            explicit OdeRKF78(real dt);

        private:
            using Coefficients = coefficients::RKF78<real>;
    };
}

#include "ode_rkf_78.tpp"
