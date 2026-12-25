#pragma once

#include "ode_base.h"

namespace ode
{
    /** Shared base for adaptive solvers that can retry rejected steps. */
    template<typename Integrator, math::Real real = double>
    class OdeAdaptive : public OdeBase<Integrator, real>
    {
    };
}

#include "ode_adaptive.tpp"
