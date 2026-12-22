#pragma once

#include "ode_base.h"

namespace ode
{
    /** @brief Base for solvers that adjust the timestep and can retry rejected steps. */
    template<typename Integrator, math::Real real = double>
    class OdeAdaptive : public OdeBase<Integrator, real>
    {
    };
}

#include "ode_adaptive.tpp"
