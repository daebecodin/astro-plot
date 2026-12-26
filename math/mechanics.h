/** @file */
/* Mass and vector spans must match. Masses must be finite and nonnegative. */
#pragma once

#include "coordinates.h"
#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace astro::math::mech
{
    namespace detail
    {
        using math::detail::check_size;

        template<math::floating_point real>
        constexpr void check_mass(real mass)
        {
            if (!math::physical::valid_mass(mass))
                throw std::invalid_argument("Mass must be finite and nonnegative");
        }

        template<math::floating_point real>
        constexpr real checked_total_mass(std::span<const real> masses)
        {
            real total_mass {};
            for (real mass : masses)
            {
                check_mass(mass);
                total_mass += mass;
            }
            if (!math::physical::valid_total_mass(total_mass))
                throw std::domain_error("Center of mass requires finite, positive total mass");

            return total_mass;
        }

        template<math::floating_point real>
        constexpr void add_weighted(vec2<real>& sum, const vec2<real>& value, real weight)
        {
            auto& [total_x, total_y] = sum;
            const auto& [x, y] = value;
            total_x += weight * x;
            total_y += weight * y;
        }

        template<math::floating_point real>
        constexpr vec2<real> relative(const vec2<real>& value, const vec2<real>& center)
        {
            const auto& [x, y] = value;
            const auto& [cx, cy] = center;
            return {x - cx, y - cy};
        }

        template<math::floating_point real>
        constexpr void add_weighted(vec3<real>& sum, const vec3<real>& value, real weight)
        {
            auto& [total_x, total_y, total_z] = sum;
            const auto& [x, y, z] = value;
            total_x += weight * x;
            total_y += weight * y;
            total_z += weight * z;
        }

        template<math::floating_point real>
        constexpr vec3<real> relative(const vec3<real>& value, const vec3<real>& center)
        {
            const auto& [x, y, z] = value;
            const auto& [cx, cy, cz] = center;
            return {x - cx, y - cy, z - cz};
        }

        /** Normalize each weight by the checked total mass before accumulating vectors. */
        template<math::floating_point real, typename Vectors>
        constexpr auto mass_weighted_average(std::span<const real> masses, const Vectors& vectors)
        {
            check_size(masses.size(), vectors.size());
            const real total = checked_total_mass(masses);
            std::ranges::range_value_t<Vectors> average {};
            for (std::size_t i = 0; i < masses.size(); ++i)
                add_weighted(average, vectors[i], masses[i] / total);
            return average;
        }

        /** Sum kinetic energies using the squared speed in the supplied dimension. */
        template<math::floating_point real, typename Vectors>
        constexpr real kinetic_energy(std::span<const real> masses, const Vectors& velocities)
        {
            check_size(masses.size(), velocities.size());
            real energy {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                check_mass(masses[i]);
                energy += (masses[i] / real{2}) * math::vec::squared_magnitude(velocities[i]);
            }
            return energy;
        }

        /** Accumulate mass times velocity in particle order. */
        template<math::floating_point real, typename Vectors>
        constexpr auto linear_momentum(std::span<const real> masses, const Vectors& velocities)
        {
            check_size(masses.size(), velocities.size());
            std::ranges::range_value_t<Vectors> momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                check_mass(masses[i]);
                add_weighted(momentum, velocities[i], masses[i]);
            }
            return momentum;
        }

        /** L = Σmᵢ[(rᵢ − R) × (vᵢ − V)], signed in 2D and vector-valued in 3D. */
        template<floating_point real>
        constexpr auto angular_momentum(std::span<const real> masses, const auto& positions,
                                         const auto& velocities)
        {
            const auto center = mass_weighted_average(masses, positions);
            const auto drift = mass_weighted_average(masses, velocities);
            decltype(vec::cross(center, drift)) momentum{};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                const auto r = relative(positions[i], center);
                const auto v = relative(velocities[i], drift);
                if constexpr (floating_point<decltype(momentum)>)
                    momentum += masses[i] * vec::cross(r, v);
                else
                    add_weighted(momentum, vec::cross(r, v), masses[i]);
            }
            return momentum;
        }
    }

    /** Split q = q₂ − q₁ so m₁q₁ + m₂q₂ = 0 for either position or velocity. */
    template<template<typename> class Vector, math::floating_point real>
        requires (std::same_as<Vector<real>, vec2<real>> || std::same_as<Vector<real>, vec3<real>>)
    [[nodiscard]] constexpr auto barycentric_pair(const Vector<real>& relative,
                                                 std::type_identity_t<real> m1,
                                                 std::type_identity_t<real> m2)
    {
        detail::check_mass(m1);
        detail::check_mass(m2);
        const auto total = m1 + m2;
        if (!physical::valid_total_mass(total))
            throw std::domain_error("A barycentric pair requires positive finite total mass");

        Vector<real> first{}, second{};
        detail::add_weighted(first, relative, -m2 / total);
        detail::add_weighted(second, relative, m1 / total);
        return std::pair{first, second};
    }

    /** Kinetic energy in the supplied frame, K = ½ Σmᵢ|vᵢ|². */
    template<math::floating_point real>
    constexpr real kinetic_energy(std::span<const real> masses,
            std::span<const vec2<real>> velocities)
    {
        return detail::kinetic_energy(masses, velocities);
    }

    /** Use all three velocity components for K = ½ Σmᵢ|vᵢ|². */
    template<math::floating_point real>
    constexpr real kinetic_energy(std::span<const real> masses,
            std::span<const vec3<real>> velocities)
    {
        return detail::kinetic_energy(masses, velocities);
    }

    /** Mechanical energy, E = K + U. */
    template<math::floating_point real>
    constexpr real total_energy(real kinetic, real potential)
    {
        return kinetic + potential;
    }

    /** Total planar momentum, P = Σmᵢvᵢ. */
    template<math::floating_point real>
    constexpr vec2<real> linear_momentum(std::span<const real> masses,
            std::span<const vec2<real>> velocities)
    {
        return detail::linear_momentum(masses, velocities);
    }

    /** Total spatial momentum, P = Σmᵢvᵢ. */
    template<math::floating_point real>
    constexpr vec3<real> linear_momentum(std::span<const real> masses,
            std::span<const vec3<real>> velocities)
    {
        return detail::linear_momentum(masses, velocities);
    }

    /** Center of mass, R = Σmᵢrᵢ / Σmᵢ. Total mass must be positive and finite. */
    template<math::floating_point real>
    constexpr vec2<real> center_of_mass(std::span<const real> masses,
            std::span<const vec2<real>> positions)
    {
        return detail::mass_weighted_average(masses, positions);
    }

    /** Mass-weighted position. Total mass must be positive and finite. */
    template<math::floating_point real>
    constexpr vec3<real> center_of_mass(std::span<const real> masses,
            std::span<const vec3<real>> positions)
    {
        return detail::mass_weighted_average(masses, positions);
    }

    /** Center-of-mass velocity, V = Σmᵢvᵢ / Σmᵢ. Total mass must be positive and finite. */
    template<math::floating_point real>
    constexpr vec2<real> center_of_mass_velocity(std::span<const real> masses,
            std::span<const vec2<real>> velocities)
    {
        return detail::mass_weighted_average(masses, velocities);
    }

    /** Mass-weighted velocity. Total mass must be positive and finite. */
    template<math::floating_point real>
    constexpr vec3<real> center_of_mass_velocity(std::span<const real> masses,
            std::span<const vec3<real>> velocities)
    {
        return detail::mass_weighted_average(masses, velocities);
    }

    /** Signed angular momentum about the center of mass in the plane. */
    template<math::floating_point real>
    constexpr real angular_momentum(std::span<const real> masses,
            std::span<const vec2<real>> positions,
            std::span<const vec2<real>> velocities)
    {
        return detail::angular_momentum(masses, positions, velocities);
    }

    /** Angular momentum about the center of mass, L = Σmᵢ[(rᵢ − R) × (vᵢ − V)]. */
    template<math::floating_point real>
    constexpr vec3<real> angular_momentum(std::span<const real> masses,
            std::span<const vec3<real>> positions,
            std::span<const vec3<real>> velocities)
    {
        return detail::angular_momentum(masses, positions, velocities);
    }

    /** K = ½ Σmᵢ|vᵢ|², using the supplied reference frame. */
    template<soa Field>
    constexpr auto kinetic_energy(
        std::span<const coordinate_type<Field>> masses, const Field& velocities)
    {
        return detail::kinetic_energy(masses, math::detail::vectors(velocities));
    }

    /** P = Σmᵢvᵢ. */
    template<soa Field>
    constexpr auto linear_momentum(
        std::span<const coordinate_type<Field>> masses, const Field& velocities)
    {
        return detail::linear_momentum(masses, math::detail::vectors(velocities));
    }

    /** R = Σmᵢrᵢ / Σmᵢ. */
    template<soa Field>
    constexpr auto center_of_mass(
        std::span<const coordinate_type<Field>> masses, const Field& positions)
    {
        return detail::mass_weighted_average(masses, math::detail::vectors(positions));
    }

    /** V = Σmᵢvᵢ / Σmᵢ. */
    template<soa Field>
    constexpr auto center_of_mass_velocity(std::span<const coordinate_type<Field>> masses,
                                            const Field& velocities)
    {
        return center_of_mass(masses, velocities);
    }

    /** Angular momentum relative to the moving center of mass. */
    template<soa Field>
    constexpr auto angular_momentum(std::span<const coordinate_type<Field>> masses,
                                    const Field& positions, const Field& velocities)
    {
        return detail::angular_momentum(masses, math::detail::vectors(positions),
                                        math::detail::vectors(velocities));
    }
}
