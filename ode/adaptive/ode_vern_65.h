#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/vern_65.h"

namespace ode
{
    /** Verner 6(5) embedded Runge–Kutta pair. */
    template<math::Real real = double>
    class OdeVern65 : public OdeEmbedded<OdeVern65<real>, real>,
                      private OdeRK<real, 9>,
                      private OdeERK<real>
    {
        using Base = OdeEmbedded<OdeVern65<real>, real>;
        friend Base;

        public:
            explicit OdeVern65(real dt);

        private:
            using Coefficients = coefficients::Vern65<real>;
    };
}

#include "ode_vern_65.tpp"
