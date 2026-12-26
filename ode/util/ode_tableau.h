#pragma once

#include "math/concepts.h"

#include <array>
#include <cstddef>

namespace astro::ode
{
    /** The concrete Runge–Kutta pair fixes the number of stages and all weights. */
    template<math::floating_point real, std::size_t stages>
    struct butcher_tableau
    {
        static_assert(stages > 0);

        /* Explicit stages use only entries below the diagonal. */
        std::array<std::array<real, stages>, stages> a {};
        std::array<real, stages> b_high {};
        std::array<real, stages> b_low {};
        std::array<real, stages> c {};  /**< Stage times as fractions of the step. */
    };
}
