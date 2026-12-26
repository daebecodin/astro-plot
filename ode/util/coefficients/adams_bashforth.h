#pragma once

#include "math/concepts.h"

#include <array>

namespace astro::ode::coefficients
{
    /** AB4 weights run from the current slope to the oldest of three previous slopes. */
    template<math::floating_point real>
    struct adams_bashforth4
    {
        static constexpr std::array<real, 4> weights {55, -59, 37, -9};
        static constexpr real divisor = 24;
    };
}
