/*
 * Algebraic Vector Class Template
 */
#pragma once

#include "concepts.h"

template<typename real>
requires math::Arithmetic<real>
struct Vec3
{
    real x, y, z;
};
