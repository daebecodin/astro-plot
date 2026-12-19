/*
 * Validation and Numerical Methods
 */
#pragma once

#include "concepts.h"

#include "vec2.h"
#include "vec3.h"

#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <type_traits>

namespace math::numeric
{
    /** @brief Check whether two values are equal. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool equal_to(real first, real second)
        {
            return std::equal_to<real>{}(first, second);
        }

    /** @brief Check whether the first value is less than the second. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool less_than(real first, real second)
        {
            return std::less<real>{}(first, second);
        }

    /** @brief Check whether the first value is less than or equal to the second. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool less_than_or_equal(real first, real second)
        {
            return std::less_equal<real>{}(first, second);
        }

    /** @brief Check whether the first value is greater than the second. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool greater_than(real first, real second)
        {
            return std::greater<real>{}(first, second);
        }

    /** @brief Check whether the first value is greater than or equal to the second. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool greater_than_or_equal(real first, real second)
        {
            return std::greater_equal<real>{}(first, second);
        }

    /**
     * @brief Check whether a value lies within both inclusive bounds.
     * \f[ l \leq x \leq u \f]
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool in_closed_range(real value, real lower, real upper)
        {
            return greater_than_or_equal(value, lower) && less_than_or_equal(value, upper);
        }

    /**
     * @brief Check whether a value lies within an inclusive lower and exclusive upper bound.
     * \f[ l \leq x < u \f]
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool in_half_open_range(real value, real lower, real upper)
        {
            return greater_than_or_equal(value, lower) && less_than(value, upper);
        }

    /**
     * @brief Check whether a value equals zero.
     * @param value Value to validate.
     * @return True if the value equals zero.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool zero(real value)
        {
            return equal_to(value, real{0});
        }

    /**
     * @brief Check whether a value differs from zero.
     * @param value Value to validate.
     * @return True if the value differs from zero.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonzero(real value)
        {
            return std::not_equal_to<real>{}(value, real{0});
        }

    /**
     * @brief Check whether a value is strictly positive.
     * @param value Value to validate.
     * @return True if the value is greater than zero.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool positive(real value)
        {
            return greater_than(value, real{0});
        }

    /**
     * @brief Check whether two collections have equal sizes.
     * @param first,second Collection sizes.
     * @return True if both sizes are equal.
     */
    constexpr bool matching_sizes(std::size_t first, std::size_t second)
    {
        return equal_to(first, second);
    }

    /**
     * @brief Check whether a value is finite.
     * @param value Value to validate.
     * @return True if the value is finite.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool finite(real value)
        {
            // std::isfinite is not constexpr in C++20.
            if (std::is_constant_evaluated())
                return in_closed_range(value, std::numeric_limits<real>::lowest(),
                        std::numeric_limits<real>::max());

            return std::isfinite(value);
        }

    /**
     * @brief Check whether a value is finite and nonnegative.
     * @param value Value to validate.
     * @return True if the value is finite and greater than or equal to zero.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonnegative_finite(real value)
        {
            return greater_than_or_equal(value, real{0}) && finite(value);
        }

    /**
     * @brief Check whether a value is finite and strictly positive.
     * @param value Value to validate.
     * @return True if the value is finite and greater than zero.
     */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool positive_finite(real value)
        {
            return positive(value) && finite(value);
        }

    /**
     * @brief Check whether every supplied value is finite and strictly positive.
     * @param values Values to validate.
     * @return True if every value is finite and greater than zero.
     */
    template<typename... real>
        requires (math::Arithmetic<real> && ...)
        constexpr bool all_positive_finite(real... values)
        {
            return (positive_finite(values) && ...);
        }

    /**
     * @brief Compute the absolute value of a real number.
     * @param value Input value.
     * @return Absolute value.
     * \f[ |x| \f]
     */
    template<typename real>
        requires math::Real<real> || std::signed_integral<real>
        constexpr real absolute_value(real value)
        {
            // std::abs for floating-point types is not constexpr in C++20.
            if (std::is_constant_evaluated())
            {
                if (less_than(value, real{0}))
                    return -value;

                if (zero(value))
                    return real{0};

                return value;
            }

            return std::abs(value);
        }

    /*
     * inverse-square calculation
     */
    template<typename real>
        requires math::Real<real>
        constexpr real inv_square(real x)
        {
            return real{1} / (x * x);
        }

    /** @brief Check whether two 2D vectors have equal components. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool equal_to(const Vec2<real>& first, const Vec2<real>& second)
        {
            return equal_to(first.x, second.x) && equal_to(first.y, second.y);
        }

    /** @brief Check whether two 3D vectors have equal components. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool equal_to(const Vec3<real>& first, const Vec3<real>& second)
        {
            return equal_to(first.x, second.x) && equal_to(first.y, second.y) && equal_to(first.z, second.z);
        }

    /** @brief Check whether every component of a 2D vector is zero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool zero(const Vec2<real>& value)
        {
            return zero(value.x) && zero(value.y);
        }

    /** @brief Check whether every component of a 3D vector is zero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool zero(const Vec3<real>& value)
        {
            return zero(value.x) && zero(value.y) && zero(value.z);
        }

    /** @brief Check whether any component of a 2D vector is nonzero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonzero(const Vec2<real>& value)
        {
            return nonzero(value.x) || nonzero(value.y);
        }

    /** @brief Check whether any component of a 3D vector is nonzero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonzero(const Vec3<real>& value)
        {
            return nonzero(value.x) || nonzero(value.y) || nonzero(value.z);
        }

    /** @brief Check whether both components of a 2D vector are finite. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool finite(const Vec2<real>& value)
        {
            return finite(value.x) && finite(value.y);
        }

    /** @brief Check whether every component of a 3D vector is finite. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool finite(const Vec3<real>& value)
        {
            return finite(value.x) && finite(value.y) && finite(value.z);
        }
}

