#pragma once

#include "ode_embedded.h"
#include "ode_rk.h"
#include "ode_erk.h"

namespace ode
{
    /** @brief Verner 6(5) embedded Runge–Kutta pair. It compares sixth- and fifth-order approximations to estimate local error. */
    class OdeVern65 : public OdeEmbedded<OdeVern65>, private OdeRK, private OdeERK
    {
    };
}
