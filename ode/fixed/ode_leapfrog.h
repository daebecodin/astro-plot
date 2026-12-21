#pragma once

#include "ode/core/ode_fixed.h"

namespace ode
{
    /** @brief Second-order leapfrog method that alternates position drifts and velocity kicks. */
    class OdeLeapfrog : public OdeFixed<OdeLeapfrog>
    {
    };
}

#include "ode_leapfrog.tpp"
