/** @file */
/* Mass and vector spans must match. Masses must be finite and nonnegative. */
#pragma once

#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cstddef>
#include <span>
#include <stdexcept>

namespace math::mech
{
    namespace detail
    {
        constexpr void check_size(std::size_t mass_count, std::size_t vector_count)
        {
            if (!math::numeric::matching_sizes(mass_count, vector_count))
                throw std::invalid_argument("Mass and vector collections must have matching sizes");
        }

        template<math::Real real>
        constexpr void check_mass(real mass)
        {
            if (!math::physical::valid_mass(mass))
                throw std::invalid_argument("Mass must be finite and nonnegative");
        }

        template<math::Real real>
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

        template<math::Real real>
        constexpr void add_weighted(Vec2<real>& sum, const Vec2<real>& value, real weight)
        {
            auto& [total_x, total_y] = sum;
            const auto& [x, y] = value;
            total_x += weight * x;
            total_y += weight * y;
        }

        template<math::Real real>
        constexpr Vec2<real> relative(const Vec2<real>& value, const Vec2<real>& center)
        {
            const auto& [x, y] = value;
            const auto& [cx, cy] = center;
            return {x - cx, y - cy};
        }

        template<math::Real real>
        constexpr void add_weighted(Vec3<real>& sum, const Vec3<real>& value, real weight)
        {
            auto& [total_x, total_y, total_z] = sum;
            const auto& [x, y, z] = value;
            total_x += weight * x;
            total_y += weight * y;
            total_z += weight * z;
        }

        template<math::Real real>
        constexpr Vec3<real> relative(const Vec3<real>& value, const Vec3<real>& center)
        {
            const auto& [x, y, z] = value;
            const auto& [cx, cy, cz] = center;
            return {x - cx, y - cy, z - cz};
        }

        /** Normalize each weight by the checked total mass before accumulating vectors. */
        template<math::Real real, typename Vector>
        constexpr Vector mass_weighted_average(std::span<const real> masses, std::span<const Vector> vectors)
        {
            check_size(masses.size(), vectors.size());
            const real total = checked_total_mass(masses);
            Vector average {};
            for (std::size_t i = 0; i < masses.size(); ++i)
                add_weighted(average, vectors[i], masses[i] / total);
            return average;
        }

        /** Sum kinetic energies using the squared speed in the supplied dimension. */
        template<math::Real real, typename Vector>
        constexpr real kinetic_energy(std::span<const real> masses, std::span<const Vector> velocities)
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
        template<math::Real real, typename Vector>
        constexpr Vector linear_momentum(std::span<const real> masses, std::span<const Vector> velocities)
        {
            check_size(masses.size(), velocities.size());
            Vector momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                check_mass(masses[i]);
                add_weighted(momentum, velocities[i], masses[i]);
            }
            return momentum;
        }
    }

    /** Kinetic energy in the supplied frame, K = ½ Σmᵢ|vᵢ|². */
    template<math::Real real>
    constexpr real kinetic_energy(std::span<const real> masses,
            std::span<const Vec2<real>> velocities)
    {
        return detail::kinetic_energy(masses, velocities);
    }

    /** Use all three velocity components for K = ½ Σmᵢ|vᵢ|². */
    template<math::Real real>
    constexpr real kinetic_energy(std::span<const real> masses,
            std::span<const Vec3<real>> velocities)
    {
        return detail::kinetic_energy(masses, velocities);
    }

    /** Mechanical energy, E = K + U. */
    template<math::Real real>
    constexpr real total_energy(real kinetic, real potential)
    {
        return kinetic + potential;
    }

    /** Total planar momentum, P = Σmᵢvᵢ. */
    template<math::Real real>
    constexpr Vec2<real> linear_momentum(std::span<const real> masses,
            std::span<const Vec2<real>> velocities)
    {
        return detail::linear_momentum(masses, velocities);
    }

    /** Total spatial momentum, P = Σmᵢvᵢ. */
    template<math::Real real>
    constexpr Vec3<real> linear_momentum(std::span<const real> masses,
            std::span<const Vec3<real>> velocities)
    {
        return detail::linear_momentum(masses, velocities);
    }

    /** Center of mass, R = Σmᵢrᵢ / Σmᵢ. Total mass must be positive and finite. */
    template<math::Real real>
    constexpr Vec2<real> center_of_mass(std::span<const real> masses,
            std::span<const Vec2<real>> positions)
    {
        return detail::mass_weighted_average(masses, positions);
    }

    /** Mass-weighted position. Total mass must be positive and finite. */
    template<math::Real real>
    constexpr Vec3<real> center_of_mass(std::span<const real> masses,
            std::span<const Vec3<real>> positions)
    {
        return detail::mass_weighted_average(masses, positions);
    }

    /** Center-of-mass velocity, V = Σmᵢvᵢ / Σmᵢ. Total mass must be positive and finite. */
    template<math::Real real>
    constexpr Vec2<real> center_of_mass_velocity(std::span<const real> masses,
            std::span<const Vec2<real>> velocities)
    {
        return detail::mass_weighted_average(masses, velocities);
    }

    /** Mass-weighted velocity. Total mass must be positive and finite. */
    template<math::Real real>
    constexpr Vec3<real> center_of_mass_velocity(std::span<const real> masses,
            std::span<const Vec3<real>> velocities)
    {
        return detail::mass_weighted_average(masses, velocities);
    }

    /** Signed z-component in the center-of-mass frame, Lz = Σmᵢ(x′ᵢvy′ᵢ − y′ᵢvx′ᵢ). */
    template<math::Real real>
    constexpr real angular_momentum(std::span<const real> masses,
            std::span<const Vec2<real>> positions,
            std::span<const Vec2<real>> velocities)
    {
        const auto center = center_of_mass(masses, positions);
        const auto drift = center_of_mass_velocity(masses, velocities);
        real momentum {};
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const auto r = detail::relative(positions[i], center);
            const auto v = detail::relative(velocities[i], drift);
            momentum += masses[i] * math::vec::cross(r, v);
        }
        return momentum;
    }

    /** Angular momentum about the center of mass, L = Σmᵢ[(rᵢ − R) × (vᵢ − V)]. */
    template<math::Real real>
    constexpr Vec3<real> angular_momentum(std::span<const real> masses,
            std::span<const Vec3<real>> positions,
            std::span<const Vec3<real>> velocities)
    {
        const auto center = center_of_mass(masses, positions);
        const auto drift = center_of_mass_velocity(masses, velocities);
        Vec3<real> momentum {};
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const auto r = detail::relative(positions[i], center);
            const auto v = detail::relative(velocities[i], drift);
            detail::add_weighted(momentum, math::vec::cross(r, v), masses[i]);
        }
        return momentum;
    }
}
