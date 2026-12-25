/** @file */
#pragma once

#include <concepts>

namespace math
{
    /** Floating-point scalars for physical calculations. */
    template<typename T>
        concept Real = std::floating_point<T>;

    /** Storage and predicates also accept integral types. */
    template<typename T>
        concept Arithmetic = std::integral<T> || Real<T>;
}
