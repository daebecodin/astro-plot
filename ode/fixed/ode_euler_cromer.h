#pragma once

#include "ode/core/ode_fixed.h"

namespace ode
{
    /** @brief Euler–Cromer method. It updates velocity first and uses the new velocity to advance position. */
    class OdeEulerCromer : public OdeFixed<OdeEulerCromer>
    {
    };
}

#include "ode_euler_cromer.tpp"
