#pragma once

#include "ode_base.h"

namespace ode
{
    /** @brief Base for solvers that adjust the timestep and can retry rejected steps. */
    template<typename Derived, math::Real real = double>
    class OdeAdaptive : public OdeBase<Derived, real>
    {
    };
}

#include "ode_adaptive.tpp"
