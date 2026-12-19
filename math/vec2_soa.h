/*
 * Structure of Arrays 2D Vector Implementation
 */
#pragma once

#include "concepts.h"

#include <array>

template<typename real>
requires math::Arithmetic<real>
struct Vec2SoA
{
    std::array<real, 3> x;
    std::array<real, 3> y;
};
