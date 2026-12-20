#pragma once

#include "ode_fixed.h"
#include "ode_rk.h"
#include "ode_erk.h"

namespace ode
{
    /** @brief Classical fourth-order Runge–Kutta method. It combines four stage derivatives per step. */
    class OdeRK4 : public OdeFixed<OdeRK4>, private OdeRK, private OdeERK
    {
    };
}
