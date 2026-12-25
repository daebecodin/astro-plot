#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/rkf_45.h"

namespace ode
{
    /** Fehlberg 4(5) embedded Runge–Kutta pair. */
    template<math::Real real = double>
    class OdeRKF45 : public OdeEmbedded<OdeRKF45<real>, real>,
                     private OdeRK<real, 6>,
                     private OdeERK<real>
    {
        using Base = OdeEmbedded<OdeRKF45<real>, real>;
        friend Base;

        public:
            explicit OdeRKF45(real dt);

        private:
            using Coefficients = coefficients::RKF45<real>;
    };
}

#include "ode_rkf_45.tpp"
