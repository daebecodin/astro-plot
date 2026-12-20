#pragma once

#include "ode_fixed.h"
#include "ode_rk.h"

namespace ode
{
    /** @brief Forward Euler method. It advances the solution using the derivative at the start of the step. */
    class OdeEuler : public OdeFixed<OdeEuler>, private OdeRK
    {
    };
}
