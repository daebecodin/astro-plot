#pragma once

#include "concepts.h"

#include <array>

template<math::Arithmetic real>
struct Vec2SoA
{
    std::array<real, 3> x;
    std::array<real, 3> y;
};
