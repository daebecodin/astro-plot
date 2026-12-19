/*
 * Structure of Arrays 3D Vector Implementation
 */
#pragma once

#include "concepts.h"

#include <array>

template<typename real>
requires math::Arithmetic<real>
struct Vec3SoA 
{
    std::array<real, 3> x;
    std::array<real, 3> y;
    std::array<real, 3> z;
};
