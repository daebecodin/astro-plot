#pragma once

#include "ode/core/ode_fixed.h"

namespace ode
{
    /** @brief Explicit Adams–Bashforth multistep method. It combines current and previous derivative evaluations to advance the solution. */
    class OdeAdamsBashforth : public OdeFixed<OdeAdamsBashforth>
    {
    };
}

#include "ode_adams_bashforth.tpp"
