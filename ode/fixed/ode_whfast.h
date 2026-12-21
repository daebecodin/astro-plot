#pragma once

#include "ode/core/ode_fixed.h"

namespace ode
{
    /** @brief WHFast symplectic integrator for nearly Keplerian systems. It splits the motion into Keplerian drifts and interaction kicks. */
    class OdeWHFast : public OdeFixed<OdeWHFast>
    {
    };
}

#include "ode_whfast.tpp"
