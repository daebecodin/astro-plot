#pragma once

#include "ode_adaptive.h"

namespace ode
{
    /** @brief Base for adaptive Runge–Kutta pairs that estimate local error by comparing two approximations of different orders. */
    template<typename Derived>
    class OdeEmbedded : public OdeAdaptive<Derived>
    {
    };
}

#include "ode_embedded.tpp"
