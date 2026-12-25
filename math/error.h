/**
 * @file error.h
 * @brief Absolute, relative and scaled numerical errors.
 */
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

    /**
     * @brief Compute the absolute difference between a value and its reference.
     * @param value Calculated value.
     * @param reference Reference value.
     * @return Absolute error.
     * \f[ E_{abs}=|x-x_{ref}| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real absolute_error(real value, real reference)
        {
            return math::numeric::absolute_value(value - reference);
        }

    /**
     * @brief Compute the relative error with respect to a reference value.
     * @param value Calculated value.
     * @param reference Nonzero reference value.
     * @return Relative error.
     * @throws std::domain_error If the reference value is zero.
     * \f[ E_{rel}=\left|\frac{x-x_{ref}}{x_{ref}}\right| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real relative_error(real value, real reference)
        {
            if (math::numeric::zero(reference))
                throw std::domain_error("Relative error requires a nonzero reference value");

            return absolute_error(value, reference) / math::numeric::absolute_value(reference);
        }

    /** @brief Compute the absolute error between two 2D vectors.
     * \f[ E_{abs}=\|\mathbf{x}-\mathbf{x}_{ref}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real absolute_error(const Vec2<real>& value, const Vec2<real>& reference)
        {
            return math::vec::distance(value, reference);
        }

    /** @brief Compute the absolute error between two 3D vectors.
     * \f[ E_{abs}=\|\mathbf{x}-\mathbf{x}_{ref}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real absolute_error(const Vec3<real>& value, const Vec3<real>& reference)
        {
            return math::vec::distance(value, reference);
        }

    /** @brief Compute the relative error between two 2D vectors.
     * \f[ E_{rel}=\frac{\|\mathbf{x}-\mathbf{x}_{ref}\|}{\|\mathbf{x}_{ref}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real relative_error(const Vec2<real>& value, const Vec2<real>& reference)
        {
            real magnitude { math::vec::magnitude(reference) };
            detail::check_reference_magnitude(magnitude);

            return absolute_error(value, reference) / magnitude;
        }

    /** @brief Compute the relative error between two 3D vectors.
     * \f[ E_{rel}=\frac{\|\mathbf{x}-\mathbf{x}_{ref}\|}{\|\mathbf{x}_{ref}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real relative_error(const Vec3<real>& value, const Vec3<real>& reference)
        {
            real magnitude { math::vec::magnitude(reference) };
            detail::check_reference_magnitude(magnitude);

            return absolute_error(value, reference) / magnitude;
        }

    namespace detail
    {
        /**
         * @brief A scalar or vector component with the selected floating-point type.
         * @tparam state_type State element type.
         * @tparam real Floating-point scalar type.
         */
        template<typename state_type, typename real>
            concept EmbeddedStateComponent = math::Real<real> &&
            (std::same_as<state_type, real> || std::same_as<state_type, Vec2<real>> ||
             std::same_as<state_type, Vec3<real>>);

        /** @brief Validate absolute and relative error tolerances. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_tolerances(real atol, real rtol)
            {
                return math::numeric::nonnegative_finite(atol) && math::numeric::nonnegative_finite(rtol) &&
                    (math::numeric::positive(atol) || math::numeric::positive(rtol));
            }

        template<typename real>
            requires math::Real<real>
            constexpr void check_tolerances(real atol, real rtol)
            {
                if (!valid_tolerances(atol, rtol))
                    throw std::invalid_argument("Error tolerances must be finite, nonnegative and not both zero");
            }

        /** @brief Check whether the embedded solutions match the size of the initial state. */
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

        /**
         * @brief Compute the scaled component error using validated tolerances.
         * \f[ E_s = \frac{|y_{high}-y_{low}|}{atol+rtol\max(|y_0|,|y_{high}|)} \f]
         */
        template<typename real>
            requires math::Real<real>
            constexpr real scaled_component_error(real initial, real high, real low, real atol, real rtol)
            {
                const real scale = checked_error_scale(initial, high, atol, rtol);

                real error { absolute_error(high, low) / scale };
                if (!math::numeric::finite(error))
                    throw std::domain_error("Embedded error must be finite");

                return error;
            }

        /** @brief Compute the maximum scaled component error of a 2D vector. */
        template<typename real>
            requires math::Real<real>
            constexpr real scaled_component_error(const Vec2<real>& initial, const Vec2<real>& high,
                    const Vec2<real>& low, real atol, real rtol)
            {
                const auto& [initial_x, initial_y] = initial;
                const auto& [high_x, high_y] = high;
                const auto& [low_x, low_y] = low;
                return std::max(scaled_component_error(initial_x, high_x, low_x, atol, rtol),
                        scaled_component_error(initial_y, high_y, low_y, atol, rtol));
            }

        /** @brief Compute the maximum scaled component error of a 3D vector. */
        template<typename real>
            requires math::Real<real>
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

        /**
         * @brief Reduce the scaled errors of a scalar or vector state to their maximum.
         * \f[ E_s=\max_i E_{s,i} \f]
         */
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
     * @brief Compute the scaled error of one embedded solution component.
     * @param initial Initial value.
     * @param high Higher-order approximation.
     * @param low Lower-order approximation.
     * @param atol Absolute tolerance.
     * @param rtol Relative tolerance.
     * @return Dimensionless scaled error.
     * @throws std::invalid_argument If the tolerances are invalid.
     * @throws std::domain_error If the error or scale is invalid.
     * \f[
     * E_s = \frac{|y_{high}-y_{low}|}{atol+rtol\max(|y_0|,|y_{high}|)}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(real initial, real high, real low, real atol, real rtol)
        {
            detail::check_tolerances(atol, rtol);
            return detail::scaled_component_error(initial, high, low, atol, rtol);
        }

    /** @brief Compute the maximum scaled error of a 2D vector.
     * \f[ E_s=\max_{i\in\{x,y\}}\frac{|y_{high,i}-y_{low,i}|}{atol+rtol\max(|y_{0,i}|,|y_{high,i}|)} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(const Vec2<real>& initial, const Vec2<real>& high,
                const Vec2<real>& low, real atol, real rtol)
        {
            detail::check_tolerances(atol, rtol);
            return detail::scaled_component_error(initial, high, low, atol, rtol);
        }

    /** @brief Compute the maximum scaled error of a 3D vector.
     * \f[ E_s=\max_{i\in\{x,y,z\}}\frac{|y_{high,i}-y_{low,i}|}{atol+rtol\max(|y_{0,i}|,|y_{high,i}|)} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(const Vec3<real>& initial, const Vec3<real>& high,
                const Vec3<real>& low, real atol, real rtol)
        {
            detail::check_tolerances(atol, rtol);
            return detail::scaled_component_error(initial, high, low, atol, rtol);
        }

    /**
     * @brief Compute the maximum scaled error across an embedded solution state.
     * @param initial Initial state components.
     * @param high Higher-order approximation components.
     * @param low Lower-order approximation components.
     * @param atol Absolute tolerance.
     * @param rtol Relative tolerance.
     * @return Maximum scaled component error.
     * @throws std::invalid_argument If the state sizes or tolerances are invalid.
     * @throws std::domain_error If any error or scale is invalid.
     * \f[
     * E_s=\max_i\frac{|y_{high,i}-y_{low,i}|}{atol+rtol\max(|y_{0,i}|,|y_{high,i}|)}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(std::span<const real> initial,
                std::span<const real> high,
                std::span<const real> low, real atol, real rtol)
        {
            return detail::scaled_state_error(initial, high, low, atol, rtol);
        }

    /** @brief Compute the maximum scaled error across a collection of 2D vectors.
     * \f[ E_s=\max_{i,j\in\{x,y\}}\frac{|y_{high,ij}-y_{low,ij}|}{atol+rtol\max(|y_{0,ij}|,|y_{high,ij}|)} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(std::span<const Vec2<real>> initial,
                std::span<const Vec2<real>> high,
                std::span<const Vec2<real>> low, real atol, real rtol)
        {
            return detail::scaled_state_error(initial, high, low, atol, rtol);
        }

    /** @brief Compute the maximum scaled error across a collection of 3D vectors.
     * \f[ E_s=\max_{i,j\in\{x,y,z\}}\frac{|y_{high,ij}-y_{low,ij}|}{atol+rtol\max(|y_{0,ij}|,|y_{high,ij}|)} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real scaled_embedded_error(std::span<const Vec3<real>> initial,
                std::span<const Vec3<real>> high,
                std::span<const Vec3<real>> low, real atol, real rtol)
        {
            return detail::scaled_state_error(initial, high, low, atol, rtol);
        }
}
