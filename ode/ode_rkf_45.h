#pragma once

#include "ode_embedded.h"
#include "ode_rk.h"
#include "ode_erk.h"

namespace ode
{
    /** @brief Fehlberg 4(5) embedded Runge–Kutta pair for adaptive integration. */
    class OdeRKF45 : public OdeEmbedded<OdeRKF45>, private OdeRK, private OdeERK
    {
    };
}
