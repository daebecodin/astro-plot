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

namespace astro::numeric
{
    /** Exact equality, including for floating-point arguments. */
    template<math::arithmetic real>
    constexpr bool equal_to(real first, real second)
    {
        return std::equal_to<real>{}(first, second);
    }

    /** Strict ordering, first < second. */
    template<math::arithmetic real>
    constexpr bool less_than(real first, real second)
    {
        return std::less<real>{}(first, second);
    }

    /** Inclusive upper bound, first ≤ second. */
    template<math::arithmetic real>
    constexpr bool less_than_or_equal(real first, real second)
    {
        return std::less_equal<real>{}(first, second);
    }

    /** Strict ordering, first > second. */
    template<math::arithmetic real>
    constexpr bool greater_than(real first, real second)
    {
        return std::greater<real>{}(first, second);
    }

    /** Inclusive lower bound, first ≥ second. */
    template<math::arithmetic real>
    constexpr bool greater_than_or_equal(real first, real second)
    {
        return std::greater_equal<real>{}(first, second);
    }

    /** Both endpoints belong to [lower, upper]. */
    template<math::arithmetic real>
    constexpr bool in_closed_range(real value, real lower, real upper)
    {
        return greater_than_or_equal(value, lower) && less_than_or_equal(value, upper);
    }

    /** Exclude the upper endpoint of [lower, upper). */
    template<math::arithmetic real>
    constexpr bool in_half_open_range(real value, real lower, real upper)
    {
        return greater_than_or_equal(value, lower) && less_than(value, upper);
    }

    /** Exact zero, including negative zero. */
    template<math::arithmetic real>
    constexpr bool zero(real value)
    {
        return equal_to(value, real{0});
    }

    /** Exact comparison against zero. */
    template<math::arithmetic real>
    constexpr bool nonzero(real value)
    {
        return std::not_equal_to<real>{}(value, real{0});
    }

    /** Strictly greater than zero. */
    template<math::arithmetic real>
    constexpr bool positive(real value)
    {
        return greater_than(value, real{0});
    }

    /** Compare collection lengths. */
    constexpr bool matching_sizes(std::size_t first, std::size_t second)
    {
        return equal_to(first, second);
    }

    /** Reject infinities and NaNs, including during constant evaluation. */
    template<math::arithmetic real>
    constexpr bool finite(real value)
    {
        /* std::isfinite is not constexpr in C++20. */
        if (std::is_constant_evaluated())
            return in_closed_range(value, std::numeric_limits<real>::lowest(),
                    std::numeric_limits<real>::max());

        return std::isfinite(value);
    }

    /** Guard unit conversions against overflow and loss of a nonzero value to zero. */
    template<math::floating_point Target, math::floating_point Source>
    [[nodiscard]] constexpr Target checked_cast(Source value)
    {
        constexpr auto limit = std::numeric_limits<Target>::max();
        if (!finite(value) || value > limit || value < -limit)
            throw std::invalid_argument("Value exceeds simulation precision");
        const auto result = static_cast<Target>(value);
        if (nonzero(value) && zero(result))
            throw std::invalid_argument("Value below simulation precision");
        return result;
    }

    /** Finite and at least zero. */
    template<math::arithmetic real>
    constexpr bool nonnegative_finite(real value)
    {
        return greater_than_or_equal(value, real{0}) && finite(value);
    }

    /** Finite and strictly positive. */
    template<math::arithmetic real>
    constexpr bool positive_finite(real value)
    {
        return positive(value) && finite(value);
    }

    /** Every argument must be finite and strictly positive. */
    template<typename... real>
        requires (math::arithmetic<real> && ...)
        constexpr bool all_positive_finite(real... values)
        {
            return (positive_finite(values) && ...);
        }

    /** Absolute value for signed integers and floating-point values. */
    template<typename real>
        requires math::floating_point<real> || std::signed_integral<real>
        constexpr real absolute_value(real value)
        {
            /* std::abs for floating-point types is not constexpr in C++20. */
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

    /** Inverse square, 1 / x². */
    template<math::floating_point real>
    constexpr real inv_square(real x)
    {
        return real{1} / (x * x);
    }

    /** Compare both coordinates exactly. */
    template<math::arithmetic real>
    constexpr bool equal_to(const vec2<real>& first, const vec2<real>& second)
    {
        const auto& [ax, ay] = first;
        const auto& [bx, by] = second;
        return equal_to(ax, bx) && equal_to(ay, by);
    }

    /** Compare all three coordinates exactly. */
    template<math::arithmetic real>
    constexpr bool equal_to(const vec3<real>& first, const vec3<real>& second)
    {
        const auto& [ax, ay, az] = first;
        const auto& [bx, by, bz] = second;
        return equal_to(ax, bx) && equal_to(ay, by) && equal_to(az, bz);
    }

    /** Both coordinates must be zero. */
    template<math::arithmetic real>
    constexpr bool zero(const vec2<real>& value)
    {
        const auto& [x, y] = value;
        return zero(x) && zero(y);
    }

    /** All three coordinates must be zero. */
    template<math::arithmetic real>
    constexpr bool zero(const vec3<real>& value)
    {
        const auto& [x, y, z] = value;
        return zero(x) && zero(y) && zero(z);
    }

    /** At least one component differs from zero. */
    template<math::arithmetic real>
    constexpr bool nonzero(const vec2<real>& value)
    {
        const auto& [x, y] = value;
        return nonzero(x) || nonzero(y);
    }

    /** At least one component differs from zero. */
    template<math::arithmetic real>
    constexpr bool nonzero(const vec3<real>& value)
    {
        const auto& [x, y, z] = value;
        return nonzero(x) || nonzero(y) || nonzero(z);
    }

    /** Both coordinates must be finite. */
    template<math::arithmetic real>
    constexpr bool finite(const vec2<real>& value)
    {
        const auto& [x, y] = value;
        return finite(x) && finite(y);
    }

    /** All three coordinates must be finite. */
    template<math::arithmetic real>
    constexpr bool finite(const vec3<real>& value)
    {
        const auto& [x, y, z] = value;
        return finite(x) && finite(y) && finite(z);
    }

    /** Radians = degrees × π / 180. */
    template<math::floating_point real>
    constexpr real degrees_to_radians(real degrees)
    {
        return degrees * (std::numbers::pi_v<real> / real{180});
    }

    /** Degrees = radians × 180 / π. */
    template<math::floating_point real>
    constexpr real radians_to_degrees(real radians)
    {
        return radians * (real{180} / std::numbers::pi_v<real>);
    }

    /** Wrap radians into [0, 2π). */
    template<math::floating_point real>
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

    /** Linear interpolation, a + t(b − a). */
    template<math::floating_point real>
    constexpr real linear_interpolation(real a, real b, real t)
    {
        return std::lerp(a, b, t);
    }

    /** Interpolate both components with the same t. */
    template<math::floating_point real>
    constexpr vec2<real> linear_interpolation(const vec2<real>& a, const vec2<real>& b, real t)
    {
        const auto& [ax, ay] = a;
        const auto& [bx, by] = b;
        return {std::lerp(ax, bx, t), std::lerp(ay, by, t)};
    }

    /** Interpolate all three components with the same t. */
    template<math::floating_point real>
    constexpr vec3<real> linear_interpolation(const vec3<real>& a, const vec3<real>& b, real t)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return {std::lerp(ax, bx, t), std::lerp(ay, by, t), std::lerp(az, bz, t)};
    }

    namespace detail
    {
        template<math::floating_point real>
        constexpr void check_root_value(real value)
        {
            if (!finite(value))
                throw std::domain_error("Root function must return finite values");
        }

        /** All polynomial coefficients must be finite. */
        template<math::floating_point real>
        constexpr bool valid_quadratic_coefficients(real a, real b, real c)
        {
            return finite(a) && finite(b) && finite(c);
        }

        /** Zero at either endpoint already gives a root. */
        template<math::floating_point real>
        constexpr bool opposite_signs(real a, real b)
        {
            return (positive(a) && less_than(b, real{0})) ||
                   (less_than(a, real{0}) && positive(b));
        }

        /** Require a finite ordered bracket, positive tolerance and nonzero iteration limit. */
        template<math::floating_point real>
        constexpr bool valid_bisection_inputs(real lower, real upper, real tolerance,
                                              std::size_t max_iterations)
        {
            return finite(lower) && finite(upper) && less_than_or_equal(lower, upper) &&
                   positive_finite(tolerance) && positive(max_iterations);
        }

        /** Stop at the requested tolerance or when the midpoint rounds to an endpoint. */
        template<math::floating_point real>
        constexpr bool bisection_converged(real lower, real midpoint, real upper, real tolerance)
        {
            return less_than_or_equal(std::max(midpoint - lower, upper - midpoint), tolerance) ||
                   equal_to(midpoint, lower) || equal_to(midpoint, upper);
        }

        template<math::floating_point real>
        constexpr real checked_sum(real sum, real value)
        {
            if (!finite(value))
                throw std::invalid_argument("Compensated summation requires finite values");

            real next { sum + value };
            if (!finite(next))
                throw std::overflow_error("Compensated sum exceeds the floating-point range");
            return next;
        }

        template<math::floating_point real>
        constexpr std::vector<real> linear_roots(real b, real c)
        {
            if (nonzero(b))
                return {-c / b};

            if (zero(c))
                throw std::domain_error("The zero polynomial has infinitely many roots");

            return {};
        }

        template<math::floating_point real>
        constexpr std::vector<real> distinct_roots(real a, real b, real c, real discriminant)
        {
            real root { std::sqrt(discriminant) };
            /* Choose the sign that avoids subtracting nearly equal values. The roots multiply to c/a. */
            real q { -(b + std::copysign(root, b)) / real{2} };
            real first { q / a };
            real second { c / q };
            return {std::min(first, second), std::max(first, second)};
        }

        template<math::floating_point real>
        constexpr std::vector<real> quadratic_roots(real a, real b, real c)
        {
            real discriminant { b * b - real{4} * a * c };
            if (less_than(discriminant, real{0}))
                return {};

            if (zero(discriminant))
                return {(-b / real{2}) / a};
            return distinct_roots(a, b, c, discriminant);
        }

        /** Preserve exact bracket endpoints when exp(log(x)) would round to a nearby value. */
        template<math::floating_point real>
        constexpr real from_log(real root, real lower, real upper, real log_lower, real log_upper)
        {
            if (equal_to(root, log_lower))
                return lower;
            if (equal_to(root, log_upper))
                return upper;

            return std::clamp(std::exp(root), lower, upper);
        }

        template<math::floating_point real>
        constexpr void narrow_bracket(real& lower, real& upper, real& lower_value, real midpoint,
                                      real middle_value)
        {
            if (opposite_signs(lower_value, middle_value))
                upper = midpoint;
            else
            {
                lower = midpoint;
                lower_value = middle_value;
            }
        }

        template<math::floating_point real, typename Function>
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

        template<math::floating_point real, typename Function>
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

        template<math::floating_point real, typename Function>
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

        template<math::floating_point real>
        constexpr void check_log_bracket(real lower, real upper, real tolerance,
                                         std::size_t max_iterations)
        {
            if (!all_positive_finite(lower, upper))
                throw std::invalid_argument(
                    "Logarithmic bisection requires finite, positive endpoints");
            if (!valid_bisection_inputs(lower, upper, tolerance, max_iterations))
                throw std::invalid_argument("Invalid logarithmic bisection bracket or settings");
        }

        /** Neumaier correction retains low-order bits lost in addition. */
        template<math::floating_point real>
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
     * Return the real roots of ax² + bx + c = 0 in ascending order. Allow a = 0.
     * Reject non-finite coefficients and the identically zero polynomial.
     */
    template<math::floating_point real>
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
     * Bisect a continuous function with a sign change or an endpoint root.
     * Reject non-finite values and throw if the iteration limit is reached.
     */
    template<typename real, typename function_type>
        requires math::floating_point<real> && std::invocable<function_type&, real> &&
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

            return detail::bracketed_root(function, lower, upper, lower_value, upper_value,
                                          tolerance, max_iterations);
        }

    /** Bisect in log space using positive endpoints. Tolerance is in log units. */
        template<typename real, typename function_type>
            requires math::floating_point<real> && std::invocable<function_type&, real> &&
                     std::convertible_to<std::invoke_result_t<function_type&, real>, real>
        constexpr real logarithmic_bisection(function_type&& function, real lower, real upper,
                                             real tolerance, std::size_t max_iterations = 200)
        {
            detail::check_log_bracket(lower, upper, tolerance, max_iterations);

            real log_lower { std::log(lower) };
            real log_upper { std::log(upper) };

            auto log_function = [&](real logarithm)
            {
                return std::invoke(function,
                                   detail::from_log(logarithm, lower, upper, log_lower, log_upper));
            };

            real root { bisection(log_function, log_lower, log_upper, tolerance, max_iterations) };
            return detail::from_log(root, lower, upper, log_lower, log_upper);
        }

    /** Neumaier sum with a correction for roundoff. */
    template<math::floating_point real>
    constexpr real compensated_sum(std::span<const real> values)
    {
        real sum {};
        real correction {};
        for (real value : values)
            detail::compensated_add(value, sum, correction);

        return sum + correction;
    }

    /** Accumulate a separate correction for each coordinate. */
    template<math::floating_point real>
    constexpr vec2<real> compensated_sum(std::span<const vec2<real>> values)
    {
        auto [sum_x, sum_y] = vec2<real>{};
        auto [correction_x, correction_y] = vec2<real>{};
        for (const auto& [x, y] : values)
        {
            detail::compensated_add(x, sum_x, correction_x);
            detail::compensated_add(y, sum_y, correction_y);
        }

        return {sum_x + correction_x, sum_y + correction_y};
    }

    /** Accumulate a separate correction for each coordinate. */
    template<math::floating_point real>
    constexpr vec3<real> compensated_sum(std::span<const vec3<real>> values)
    {
        auto [sum_x, sum_y, sum_z] = vec3<real>{};
        auto [correction_x, correction_y, correction_z] = vec3<real>{};
        for (const auto& [x, y, z] : values)
        {
            detail::compensated_add(x, sum_x, correction_x);
            detail::compensated_add(y, sum_y, correction_y);
            detail::compensated_add(z, sum_z, correction_z);
        }

        return {sum_x + correction_x, sum_y + correction_y, sum_z + correction_z};
    }
}

