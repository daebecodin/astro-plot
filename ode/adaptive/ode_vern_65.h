#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /** Verner 6(5) embedded Runge–Kutta pair. */
    template<math::Real real = double>
    class OdeVern65 : public OdeEmbedded<OdeVern65<real>, real>,
                      private OdeRK<real, 9>,
                      private OdeERK<real>
    {
    };
}

#include "ode_vern_65.tpp"
