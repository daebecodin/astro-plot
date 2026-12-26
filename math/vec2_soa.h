#pragma once

#include "concepts.h"

#include <array>

namespace astro
{
    template<math::arithmetic real>
    struct vec2_soa
    {
        std::array<real, 3> x;
        std::array<real, 3> y;
    };
}
