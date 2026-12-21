#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/workspace/ode_rk.h"
#include "ode/workspace/ode_erk.h"

namespace ode
{
    /** @brief Dormand–Prince 5(4) embedded Runge–Kutta pair. The fourth-order estimate provides an error check for the fifth-order solution. */
    class OdeDoPri54 : public OdeEmbedded<OdeDoPri54>, private OdeRK, private OdeERK
    {
    };
}

#include "ode_dopri_54.tpp"
