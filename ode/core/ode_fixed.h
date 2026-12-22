#pragma once

#include "ode_base.h"

namespace ode
{
    /** @brief Base for solvers that advance the solution using a prescribed timestep. */
    template<typename Integrator, math::Real real = double>
    class OdeFixed : public OdeBase<Integrator, real>
    {
    };
}

#include "ode_fixed.tpp"
