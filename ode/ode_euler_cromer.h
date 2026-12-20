#pragma once

#include "ode_fixed.h"

namespace ode
{
    /** @brief Euler–Cromer method. It updates velocity first and uses the new velocity to advance position. */
    class OdeEulerCromer : public OdeFixed<OdeEulerCromer>
    {
    };
}
