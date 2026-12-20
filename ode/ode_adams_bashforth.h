#pragma once

#include "ode_fixed.h"

namespace ode
{
    /** @brief Explicit Adams–Bashforth multistep method. It combines current and previous derivative evaluations to advance the solution. */
    class OdeAdamsBashforth : public OdeFixed<OdeAdamsBashforth>
    {
    };
}
