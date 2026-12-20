#pragma once

#include "ode_embedded.h"
#include "ode_rk.h"
#include "ode_erk.h"

namespace ode
{
    /** @brief Fehlberg 7(8) embedded Runge–Kutta pair for high-order adaptive integration. */
    class OdeRKF78 : public OdeEmbedded<OdeRKF78>, private OdeRK, private OdeERK
    {
    };
}
