#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/workspace/ode_rk.h"
#include "ode/workspace/ode_erk.h"

namespace ode
{
    /** @brief Classical fourth-order Runge–Kutta method. It combines four stage derivatives per step. */
    class OdeRK4 : public OdeFixed<OdeRK4>, private OdeRK, private OdeERK
    {
    };
}

#include "ode_rk_4.tpp"
