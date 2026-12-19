/*
 * 2D Algebraic Vector Class Template
 */
#pragma once

#include "concepts.h"

template<typename real>
requires math::Arithmetic<real>
struct Vec2
{
    real x, y;
};
