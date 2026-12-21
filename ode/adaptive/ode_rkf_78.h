#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/workspace/ode_rk.h"
#include "ode/workspace/ode_erk.h"

namespace ode
{
    /** @brief Fehlberg 7(8) embedded Runge–Kutta pair for high-order adaptive integration. */
    class OdeRKF78 : public OdeEmbedded<OdeRKF78>, private OdeRK, private OdeERK
    {
    };
}

#include "ode_rkf_78.tpp"
