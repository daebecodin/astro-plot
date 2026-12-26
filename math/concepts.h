/** @file */
#pragma once

#include <concepts>

namespace astro::math
{
    /** Floating-point scalars for physical calculations. */
    template<typename T>
        concept floating_point = std::floating_point<T>;

    /** Storage and predicates also accept integral types. */
    template<typename T>
        concept arithmetic = std::integral<T> || floating_point<T>;
}
