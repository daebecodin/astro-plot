#pragma once

#include "ode_adaptive.h"

namespace ode
{
    /** Embedded Runge–Kutta pairs estimate error by comparing two solution orders. */
    template<typename Integrator, math::Real real = double>
    class OdeEmbedded : public OdeAdaptive<Integrator, real>
    {
    };
}

#include "ode_embedded.tpp"
