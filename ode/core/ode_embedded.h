#pragma once

#include "ode_adaptive.h"

namespace ode
{
    /**
     * @brief Base for adaptive Runge–Kutta pairs that compare two solution orders.
     * @tparam Integrator Concrete embedded integrator.
     * @tparam real Floating-point type shared by the solver and its stages.
     */
    template<typename Integrator, math::Real real = double>
    class OdeEmbedded : public OdeAdaptive<Integrator, real>
    {
    };
}

#include "ode_embedded.tpp"
