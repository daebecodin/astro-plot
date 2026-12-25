#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * @brief Dormand–Prince 5(4) embedded Runge–Kutta pair. The fourth-order estimate provides an error check for the fifth-order solution.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeDoPri54 : public OdeEmbedded<OdeDoPri54<real>, real>,
                       private OdeRK<real, 7>,
                       private OdeERK<real>
    {
    };
}

#include "ode_dopri_54.tpp"
