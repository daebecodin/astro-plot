#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/workspace/ode_rk.h"
#include "ode/workspace/ode_erk.h"

namespace ode
{
    /** @brief Fehlberg 4(5) embedded Runge–Kutta pair for adaptive integration. */
    class OdeRKF45 : public OdeEmbedded<OdeRKF45>, private OdeRK, private OdeERK
    {
    };
}

#include "ode_rkf_45.tpp"
