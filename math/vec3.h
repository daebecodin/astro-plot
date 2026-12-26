#pragma once

#include "concepts.h"

namespace astro
{
    template<math::arithmetic real>
    struct vec3
    {
        real x, y, z;
    };
}
