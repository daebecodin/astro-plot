/*
 * Validation and Numerical Methods
 */
#pragma once

#include "concepts.h"

#include "vec2.h"
#include "vec3.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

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
            const auto& [ax, ay] = first;
            const auto& [bx, by] = second;
            return equal_to(ax, bx) && equal_to(ay, by);
        }

    /** @brief Check whether two 3D vectors have equal components. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool equal_to(const Vec3<real>& first, const Vec3<real>& second)
        {
            const auto& [ax, ay, az] = first;
            const auto& [bx, by, bz] = second;
            return equal_to(ax, bx) && equal_to(ay, by) && equal_to(az, bz);
        }

    /** @brief Check whether every component of a 2D vector is zero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool zero(const Vec2<real>& value)
        {
            const auto& [x, y] = value;
            return zero(x) && zero(y);
        }

    /** @brief Check whether every component of a 3D vector is zero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool zero(const Vec3<real>& value)
        {
            const auto& [x, y, z] = value;
            return zero(x) && zero(y) && zero(z);
        }

    /** @brief Check whether any component of a 2D vector is nonzero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonzero(const Vec2<real>& value)
        {
            const auto& [x, y] = value;
            return nonzero(x) || nonzero(y);
        }

    /** @brief Check whether any component of a 3D vector is nonzero. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool nonzero(const Vec3<real>& value)
        {
            const auto& [x, y, z] = value;
            return nonzero(x) || nonzero(y) || nonzero(z);
        }

    /** @brief Check whether both components of a 2D vector are finite. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool finite(const Vec2<real>& value)
        {
            const auto& [x, y] = value;
            return finite(x) && finite(y);
        }

    /** @brief Check whether every component of a 3D vector is finite. */
    template<typename real>
        requires math::Arithmetic<real>
        constexpr bool finite(const Vec3<real>& value)
        {
            const auto& [x, y, z] = value;
            return finite(x) && finite(y) && finite(z);
        }

    /** @brief Convert an angle in degrees to radians.
     * \f[ \theta_{rad}=\theta_{deg}\pi/180 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real degrees_to_radians(real degrees)
        {
            return degrees * (std::numbers::pi_v<real> / real{180});
        }

    /** @brief Convert an angle in radians to degrees.
     * \f[ \theta_{deg}=\theta_{rad}180/\pi \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real radians_to_degrees(real radians)
        {
            return radians * (real{180} / std::numbers::pi_v<real>);
        }

    /** @brief Wrap an angle in radians to [0, 2*pi).
     * \f[ \theta_{wrapped}=\theta\bmod 2\pi \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real wrap_angle(real radians)
        {
            real full_turn { real{2} * std::numbers::pi_v<real> };
            real wrapped { std::fmod(radians, full_turn) };
            if (less_than(wrapped, real{0}))
                wrapped += full_turn;

            if (equal_to(wrapped, full_turn))
                return real{0};

            return wrapped;
        }

    /** @brief Linearly interpolate between two scalar values.
     * \f[ x(t)=(1-t)a+tb \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real linear_interpolation(real a, real b, real t)
        {
            return std::lerp(a, b, t);
        }

    /** @brief Linearly interpolate between two 2D vectors.
     * \f[ \mathbf{x}(t)=(1-t)\mathbf{a}+t\mathbf{b} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> linear_interpolation(const Vec2<real>& a, const Vec2<real>& b, real t)
        {
            const auto& [ax, ay] = a;
            const auto& [bx, by] = b;
            return {std::lerp(ax, bx, t), std::lerp(ay, by, t)};
        }

    /** @brief Linearly interpolate between two 3D vectors.
     * \f[ \mathbf{x}(t)=(1-t)\mathbf{a}+t\mathbf{b} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> linear_interpolation(const Vec3<real>& a, const Vec3<real>& b, real t)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return {std::lerp(ax, bx, t), std::lerp(ay, by, t), std::lerp(az, bz, t)};
        }

    namespace detail
    {
        template<Real real>
        constexpr void check_root_value(real value)
        {
            if (!finite(value))
                throw std::domain_error("Root function must return finite values");
        }

        /** @brief Validate coefficients of a real polynomial. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_quadratic_coefficients(real a, real b, real c)
            {
                return finite(a) && finite(b) && finite(c);
            }

        /** @brief Check whether two nonzero function values have opposite signs. */
        template<typename real>
            requires math::Real<real>
            constexpr bool opposite_signs(real a, real b)
            {
                return (positive(a) && less_than(b, real{0})) ||
                       (less_than(a, real{0}) && positive(b));
            }

        /** @brief Validate the initial bracket, tolerance and iteration limit. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_bisection_inputs(real lower, real upper, real tolerance, std::size_t max_iterations)
            {
                return finite(lower) && finite(upper) && less_than_or_equal(lower, upper) &&
                       positive_finite(tolerance) && positive(max_iterations);
            }

        /** @brief Check whether a bracket has reached its tolerance or floating-point resolution. */
        template<typename real>
            requires math::Real<real>
            constexpr bool bisection_converged(real lower, real midpoint, real upper, real tolerance)
            {
                return less_than_or_equal(std::max(midpoint - lower, upper - midpoint), tolerance) ||
                       equal_to(midpoint, lower) || equal_to(midpoint, upper);
            }

        template<math::Real real>
        constexpr real checked_sum(real sum, real value)
        {
            if (!finite(value))
                throw std::invalid_argument("Compensated summation requires finite values");

            real next { sum + value };
            if (!finite(next))
                throw std::overflow_error("Compensated sum exceeds the floating-point range");
            return next;
        }

        template<math::Real real>
        constexpr std::vector<real> linear_roots(real b, real c)
        {
            if (nonzero(b))
                return {-c / b};

            if (zero(c))
                throw std::domain_error("The zero polynomial has infinitely many roots");

            return {};
        }

        template<math::Real real>
        constexpr std::vector<real> distinct_roots(real a, real b, real c, real discriminant)
        {
            real root { std::sqrt(discriminant) };
            real q { -(b + std::copysign(root, b)) / real{2} };
            real first { q / a };
            real second { c / q };
            return {std::min(first, second), std::max(first, second)};
        }

        template<math::Real real>
        constexpr std::vector<real> quadratic_roots(real a, real b, real c)
        {
            real discriminant { b * b - real{4} * a * c };
            if (less_than(discriminant, real{0}))
                return {};

            if (zero(discriminant))
                return {(-b / real{2}) / a};
            return distinct_roots(a, b, c, discriminant);
        }

        template<math::Real real>
        constexpr real from_log(real root, real lower, real upper, real log_lower, real log_upper)
        {
            if (equal_to(root, log_lower))
                return lower;
            if (equal_to(root, log_upper))
                return upper;

            return std::clamp(std::exp(root), lower, upper);
        }

        template<math::Real real>
        constexpr void narrow_bracket(real& lower, real& upper, real& lower_value, real midpoint, real middle_value)
        {
            if (opposite_signs(lower_value, middle_value))
                upper = midpoint;
            else
            {
                lower = midpoint;
                lower_value = middle_value;
            }
        }

        template<math::Real real, typename Function>
        constexpr bool bisect_once(Function& function, real& lower, real& upper, real& lower_value,
                                   real tolerance, real midpoint)
        {
            if (bisection_converged(lower, midpoint, upper, tolerance))
                return true;

            real middle_value { static_cast<real>(std::invoke(function, midpoint)) };
            check_root_value(middle_value);
            if (zero(middle_value))
                return true;
            narrow_bracket(lower, upper, lower_value, midpoint, middle_value);
            return false;
        }

        template<math::Real real, typename Function>
        constexpr real bisect(Function& function, real lower, real upper, real lower_value,
                              real tolerance, std::size_t max_iterations)
        {
            for (std::size_t i = 0; i < max_iterations; ++i)
            {
                real midpoint { std::midpoint(lower, upper) };
                if (bisect_once(function, lower, upper, lower_value, tolerance, midpoint))
                    return midpoint;
            }

            real midpoint { std::midpoint(lower, upper) };
            if (bisection_converged(lower, midpoint, upper, tolerance))
                return midpoint;

            throw std::runtime_error("Bisection iteration limit reached");
        }

        template<math::Real real, typename Function>
        constexpr real bracketed_root(Function& function, real lower, real upper, real lower_value,
                                      real upper_value, real tolerance, std::size_t max_iterations)
        {
            if (zero(lower_value))
                return lower;
            if (zero(upper_value))
                return upper;
            if (!opposite_signs(lower_value, upper_value))
                throw std::invalid_argument("Bisection endpoints must bracket a root");
            return bisect(function, lower, upper, lower_value, tolerance, max_iterations);
        }

        template<math::Real real>
        constexpr void check_log_bracket(real lower, real upper, real tolerance, std::size_t max_iterations)
        {
            if (!all_positive_finite(lower, upper))
                throw std::invalid_argument("Logarithmic bisection requires finite, positive endpoints");
            if (!valid_bisection_inputs(lower, upper, tolerance, max_iterations))
                throw std::invalid_argument("Invalid logarithmic bisection bracket or settings");
        }

        /**
         * @brief Accumulate one finite value using Neumaier compensated summation.
         */
        template<typename real>
            requires math::Real<real>
            constexpr void compensated_add(real value, real& sum, real& correction)
            {
                const real next = checked_sum(sum, value);

                if (greater_than_or_equal(absolute_value(sum), absolute_value(value)))
                    correction += (sum - next) + value;
                else
                    correction += (value - next) + sum;

                sum = next;
            }
    }

    /**
     * @brief Solve a quadratic or linear equation for its real roots.
     * @return Zero, one, or two real roots in ascending order.
     * @throws std::invalid_argument If any coefficient is nonfinite.
     * @throws std::domain_error If every coefficient is zero.
     * \f[ ax^2+bx+c=0, \qquad x=\frac{-b\pm\sqrt{b^2-4ac}}{2a} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr std::vector<real> solve_quadratic(real a, real b, real c)
        {
            if (!detail::valid_quadratic_coefficients(a, b, c))
                throw std::invalid_argument("Polynomial coefficients must be finite");

            if (zero(a))
                return detail::linear_roots(b, c);
            const real scale = std::max({absolute_value(a), absolute_value(b), absolute_value(c)});
            return detail::quadratic_roots(a / scale, b / scale, c / scale);
        }

    /**
     * @brief Find a root of a continuous function in a sign-changing bracket.
     * @param function Scalar function of one real argument.
     * @param lower,upper Finite ordered bracket endpoints.
     * @param tolerance Maximum bracket half-width in the root variable.
     * @param max_iterations Maximum number of bisection iterations.
     * @return Approximate root.
     * @throws std::invalid_argument If the bracket or settings are invalid.
     * @throws std::domain_error If the function returns a nonfinite value.
     * @throws std::runtime_error If the iteration limit is reached.
     * \f[ x_m=\frac{x_l+x_u}{2} \f]
     */
    template<typename real, typename function_type>
        requires math::Real<real> && std::invocable<function_type&, real> &&
                 std::convertible_to<std::invoke_result_t<function_type&, real>, real>
        constexpr real bisection(function_type&& function, real lower, real upper, real tolerance,
                                 std::size_t max_iterations = 200)
        {
            if (!detail::valid_bisection_inputs(lower, upper, tolerance, max_iterations))
                throw std::invalid_argument("Invalid bisection bracket or settings");

            real lower_value { static_cast<real>(std::invoke(function, lower)) };
            real upper_value { static_cast<real>(std::invoke(function, upper)) };
            detail::check_root_value(lower_value);
            detail::check_root_value(upper_value);

            return detail::bracketed_root(function, lower, upper, lower_value, upper_value, tolerance, max_iterations);
        }

    /**
     * @brief Find a positive root by bisecting the logarithm of the root variable.
     * @param function Scalar function of one real argument.
     * @param lower,upper Positive bracket endpoints.
     * @param tolerance Tolerance in logarithmic space.
     * @param max_iterations Maximum number of bisection iterations.
     * \f[ x_m=\exp\left(\frac{\ln x_l+\ln x_u}{2}\right) \f]
     */
    template<typename real, typename function_type>
        requires math::Real<real> && std::invocable<function_type&, real> &&
                 std::convertible_to<std::invoke_result_t<function_type&, real>, real>
        constexpr real logarithmic_bisection(function_type&& function, real lower, real upper, real tolerance,
                                             std::size_t max_iterations = 200)
        {
            detail::check_log_bracket(lower, upper, tolerance, max_iterations);

            real log_lower { std::log(lower) };
            real log_upper { std::log(upper) };

            auto log_function = [&](real logarithm)
            {
                return std::invoke(function, detail::from_log(logarithm, lower, upper, log_lower, log_upper));
            };

            real root { bisection(log_function, log_lower, log_upper, tolerance, max_iterations) };
            return detail::from_log(root, lower, upper, log_lower, log_upper);
        }

    /** @brief Sum scalar values using Neumaier compensated summation.
     * \f[ S=\sum_i x_i \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real compensated_sum(std::span<const real> values)
        {
            real sum {};
            real correction {};
            for (real value : values)
                detail::compensated_add(value, sum, correction);

            return sum + correction;
        }

    /** @brief Sum 2D vectors using componentwise compensated summation.
     * \f[ \mathbf{S}=\sum_i\mathbf{x}_i \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> compensated_sum(std::span<const Vec2<real>> values)
        {
            auto [sum_x, sum_y] = Vec2<real>{};
            auto [correction_x, correction_y] = Vec2<real>{};
            for (const auto& [x, y] : values)
            {
                detail::compensated_add(x, sum_x, correction_x);
                detail::compensated_add(y, sum_y, correction_y);
            }

            return {sum_x + correction_x, sum_y + correction_y};
        }

    /** @brief Sum 3D vectors using componentwise compensated summation.
     * \f[ \mathbf{S}=\sum_i\mathbf{x}_i \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> compensated_sum(std::span<const Vec3<real>> values)
        {
            auto [sum_x, sum_y, sum_z] = Vec3<real>{};
            auto [correction_x, correction_y, correction_z] = Vec3<real>{};
            for (const auto& [x, y, z] : values)
            {
                detail::compensated_add(x, sum_x, correction_x);
                detail::compensated_add(y, sum_y, correction_y);
                detail::compensated_add(z, sum_z, correction_z);
            }

            return {sum_x + correction_x, sum_y + correction_y, sum_z + correction_z};
        }
}

