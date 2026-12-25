/** @file */
#pragma once

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <algorithm>
#include <cstddef>
#include <span>
#include <stdexcept>

namespace math::error
{
    namespace detail
    {
        template<Real real>
        constexpr void check_reference_magnitude(real magnitude)
        {
            if (math::numeric::zero(magnitude))
                throw std::domain_error("Relative error requires a nonzero reference vector");
        }
    }

    /** Absolute error, |value − reference|. */
    template<math::Real real>
    constexpr real absolute_error(real value, real reference)
    {
        return math::numeric::absolute_value(value - reference);
    }

    /** Relative error, |value − reference| / |reference|. The reference must be nonzero. */
    template<math::Real real>
    constexpr real relative_error(real value, real reference)
    {
        if (math::numeric::zero(reference))
            throw std::domain_error("Relative error requires a nonzero reference value");

        return absolute_error(value, reference) / math::numeric::absolute_value(reference);
    }

    /** Vector errors use Euclidean distance. */
    template<math::Real real>
    constexpr real absolute_error(const Vec2<real>& value, const Vec2<real>& reference)
    {
        return math::vec::distance(value, reference);
    }

    /** Euclidean distance between the two vectors. */
    template<math::Real real>
    constexpr real absolute_error(const Vec3<real>& value, const Vec3<real>& reference)
    {
        return math::vec::distance(value, reference);
    }

    /** Divide the distance by the nonzero reference length. */
    template<math::Real real>
    constexpr real relative_error(const Vec2<real>& value, const Vec2<real>& reference)
    {
        real magnitude { math::vec::magnitude(reference) };
        detail::check_reference_magnitude(magnitude);

        return absolute_error(value, reference) / magnitude;
    }

    /** Divide the distance by the nonzero reference length. */
    template<math::Real real>
    constexpr real relative_error(const Vec3<real>& value, const Vec3<real>& reference)
    {
        real magnitude { math::vec::magnitude(reference) };
        detail::check_reference_magnitude(magnitude);

        return absolute_error(value, reference) / magnitude;
    }

    /** Both tolerances must be finite and nonnegative, with at least one positive. */
    template<math::Real real>
    constexpr bool valid_tolerances(real atol, real rtol)
    {
        return math::numeric::nonnegative_finite(atol) && math::numeric::nonnegative_finite(rtol) &&
            (math::numeric::positive(atol) || math::numeric::positive(rtol));
    }

    /** Reject invalid settings before an error estimate or configuration update. */
    template<math::Real real>
    constexpr void check_tolerances(real atol, real rtol)
    {
        if (!valid_tolerances(atol, rtol))
            throw std::invalid_argument("Error tolerances must be finite, nonnegative and not both zero");
    }

    namespace detail
    {
        /** Scalar, Vec2 or Vec3 with the solver's precision. */
        template<typename state_type, typename real>
            concept EmbeddedStateComponent = math::Real<real> &&
            (std::same_as<state_type, real> || std::same_as<state_type, Vec2<real>> ||
             std::same_as<state_type, Vec3<real>>);

        /** All three states must cover the same components. */
        constexpr bool matching_state_sizes(std::size_t initial, std::size_t high, std::size_t low)
        {
            return math::numeric::matching_sizes(initial, high) &&
                math::numeric::matching_sizes(initial, low);
        }

        template<math::Real real>
        constexpr real checked_error_scale(real initial, real high, real atol, real rtol)
        {
            real magnitude { std::max(math::numeric::absolute_value(initial),
                    math::numeric::absolute_value(high)) };
            real scale { atol + rtol * magnitude };
            if (!math::numeric::positive_finite(scale))
                throw std::domain_error("Error scale must be finite and positive");
            return scale;
        }

        /** Use validated tolerances and reject a zero or non-finite error scale. */
        template<math::Real real>
        constexpr real scaled_component_error(real initial, real high, real low, real atol, real rtol)
        {
            const real scale = checked_error_scale(initial, high, atol, rtol);

            real error { absolute_error(high, low) / scale };
            if (!math::numeric::finite(error))
                throw std::domain_error("Embedded error must be finite");

            return error;
        }

        /** Take the larger scaled component error. */
        template<math::Real real>
        constexpr real scaled_component_error(const Vec2<real>& initial, const Vec2<real>& high,
                const Vec2<real>& low, real atol, real rtol)
        {
            const auto& [initial_x, initial_y] = initial;
            const auto& [high_x, high_y] = high;
            const auto& [low_x, low_y] = low;
            return std::max(scaled_component_error(initial_x, high_x, low_x, atol, rtol),
                    scaled_component_error(initial_y, high_y, low_y, atol, rtol));
        }

        /** Take the largest scaled component error. */
        template<math::Real real>
        constexpr real scaled_component_error(const Vec3<real>& initial, const Vec3<real>& high,
                const Vec3<real>& low, real atol, real rtol)
        {
            const auto& [initial_x, initial_y, initial_z] = initial;
            const auto& [high_x, high_y, high_z] = high;
            const auto& [low_x, low_y, low_z] = low;
            return std::max({scaled_component_error(initial_x, high_x, low_x, atol, rtol),
                    scaled_component_error(initial_y, high_y, low_y, atol, rtol),
                    scaled_component_error(initial_z, high_z, low_z, atol, rtol)});
        }

        /** Reduce component errors across all entries, checking tolerances once. */
        template<typename real, typename state_type>
            requires EmbeddedStateComponent<state_type, real>
            constexpr real scaled_state_error(std::span<const state_type> initial,
                    std::span<const state_type> high,
                    std::span<const state_type> low, real atol, real rtol)
            {
                if (!matching_state_sizes(initial.size(), high.size(), low.size()))
                    throw std::invalid_argument("Embedded solution states must have matching sizes");

                check_tolerances(atol, rtol);

                real maximum_error {};
                for (std::size_t i = 0; i < initial.size(); ++i)
                {
                    real error { scaled_component_error(initial[i], high[i], low[i], atol, rtol) };
                    maximum_error = std::max(maximum_error, error);
                }

                return maximum_error;
            }
    }

    /**
     * Scaled error = |high − low| / (atol + rtol × max(|initial|, |high|)).
     * The scale must be positive and finite, even when both estimates agree.
     */
    template<math::Real real>
    constexpr real scaled_embedded_error(real initial, real high, real low, real atol, real rtol)
    {
        check_tolerances(atol, rtol);
        return detail::scaled_component_error(initial, high, low, atol, rtol);
    }

    /** Maximum scaled error across x and y. */
    template<math::Real real>
    constexpr real scaled_embedded_error(const Vec2<real>& initial, const Vec2<real>& high,
            const Vec2<real>& low, real atol, real rtol)
    {
        check_tolerances(atol, rtol);
        return detail::scaled_component_error(initial, high, low, atol, rtol);
    }

    /** Maximum scaled error across x, y and z. */
    template<math::Real real>
    constexpr real scaled_embedded_error(const Vec3<real>& initial, const Vec3<real>& high,
            const Vec3<real>& low, real atol, real rtol)
    {
        check_tolerances(atol, rtol);
        return detail::scaled_component_error(initial, high, low, atol, rtol);
    }

    /** Maximum scaled error across equal-length states. */
    template<math::Real real>
    constexpr real scaled_embedded_error(std::span<const real> initial,
            std::span<const real> high,
            std::span<const real> low, real atol, real rtol)
    {
        return detail::scaled_state_error(initial, high, low, atol, rtol);
    }

    /** Maximum over all entries and both coordinates. */
    template<math::Real real>
    constexpr real scaled_embedded_error(std::span<const Vec2<real>> initial,
            std::span<const Vec2<real>> high,
            std::span<const Vec2<real>> low, real atol, real rtol)
    {
        return detail::scaled_state_error(initial, high, low, atol, rtol);
    }

    /** Maximum over all entries and all three coordinates. */
    template<math::Real real>
    constexpr real scaled_embedded_error(std::span<const Vec3<real>> initial,
            std::span<const Vec3<real>> high,
            std::span<const Vec3<real>> low, real atol, real rtol)
    {
        return detail::scaled_state_error(initial, high, low, atol, rtol);
    }
}
