#pragma once

#include "ode_base.h"

namespace ode
{
    /** @brief Base for solvers that advance the solution using a prescribed timestep. */
    template<typename Derived, math::Real real = double>
    class OdeFixed : public OdeBase<Derived, real>
    {
    };
}

#include "ode_fixed.tpp"
