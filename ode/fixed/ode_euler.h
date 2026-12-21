#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/workspace/ode_rk.h"

namespace ode
{
    /** @brief Forward Euler method. It advances the solution using the derivative at the start of the step. */
    class OdeEuler : public OdeFixed<OdeEuler>, private OdeRK
    {
    };
}

#include "ode_euler.tpp"
