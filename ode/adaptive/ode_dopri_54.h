#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"
#include "ode/util/coefficients/dopri_54.h"

namespace ode
{
    /** Dormand–Prince 5(4) uses the fourth-order estimate to check the fifth-order solution. */
    template<math::Real real = double>
    class OdeDoPri54 : public OdeEmbedded<OdeDoPri54<real>, real>,
                       private OdeRK<real, 7>,
                       private OdeERK<real>
    {
        using Base = OdeEmbedded<OdeDoPri54<real>, real>;
        friend Base;

        public:
            explicit OdeDoPri54(real dt);

        private:
            using Coefficients = coefficients::DoPri54<real>;
    };
}

#include "ode_dopri_54.tpp"
