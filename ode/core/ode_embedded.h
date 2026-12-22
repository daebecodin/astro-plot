#pragma once

#include "ode_adaptive.h"

namespace ode
{
    /** @brief Base for adaptive Runge–Kutta pairs that estimate local error by comparing two approximations of different orders. */
    template<typename Integrator>
    class OdeEmbedded : public OdeAdaptive<Integrator>
    {
    };
}

#include "ode_embedded.tpp"
