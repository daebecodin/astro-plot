#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /** Dormand–Prince 5(4) uses the fourth-order estimate to check the fifth-order solution. */
    template<math::Real real = double>
    class OdeDoPri54 : public OdeEmbedded<OdeDoPri54<real>, real>,
                       private OdeRK<real, 7>,
                       private OdeERK<real>
    {
    };
}

#include "ode_dopri_54.tpp"
