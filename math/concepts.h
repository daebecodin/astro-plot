/**
 * @file concepts.h
 * @brief Shared C++20 type constraints for the math library.
 */
#pragma once

#include <concepts>

namespace math
{
    /**
     * @brief Floating-point scalar types used by numerical and physical calculations.
     * @tparam T Scalar type to check.
     */
    template<typename T>
        concept Real = std::floating_point<T>;

    /**
     * @brief Integral or floating-point types used by general validation and storage.
     * @tparam T Scalar type to check.
     */
    template<typename T>
        concept Arithmetic = std::integral<T> || Real<T>;
}
