/* Gravity defaults to SI units. Supply G explicitly for other unit systems. */
#pragma once

#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cassert>
#include <cmath>
#include <stdexcept>
#include <type_traits>

namespace math::grav
{
    namespace detail
    {
        template<Real real>
        constexpr void check_separation(real r_epsilon)
        {
            if (!math::numeric::positive(r_epsilon))
                throw std::domain_error("Softened distance must be positive");
        }
    }

    /* universal gravitational constant */
    constexpr double G { 6.67430e-11 };

    /** Keep the SI constant at its original precision or the wider simulation precision. */
    template<math::Real real>
    using constant_type = std::common_type_t<real, double>;

    /** Point-mass acceleration magnitude, Gm / r² for r > 0. */
    template<math::Real real>
    [[nodiscard]] constexpr real accel_mag(real m, real r, constant_type<real> g = G)
    {
        assert(math::numeric::positive(r));
        real inv_r_squared = math::numeric::inv_square(r);
        return static_cast<real>(g * m * inv_r_squared);
    }

    /** Square the softening length after checking it is finite and nonnegative. */
    template<math::Real real>
    constexpr real checked_softening_squared(real softening)
    {
        if (!math::physical::valid_softening(softening))
            throw std::invalid_argument("Softening must be finite and nonnegative");

        return softening * softening;
    }

    /** Squared softened separation, s² = dx² + dy² + dz² + ε². */
    template<math::Real real>
    constexpr real softened_distance_squared(real dx, real dy, real dz, real softening)
    {
        real distance_squared { math::vec::squared_magnitude(dx, dy, dz) };
        real softening_squared { checked_softening_squared(softening) };

        return distance_squared + softening_squared;
    }

    /** Softened separation, s = √(r² + ε²). */
    template<math::Real real>
    constexpr real softened_distance(real dx, real dy, real dz, real softening)
    {
        return std::sqrt(softened_distance_squared(dx, dy, dz, softening));
    }

    /** Gravitational parameter, μ = Gm. */
    template<math::Real real>
    [[nodiscard]] constexpr real gravitational_parameter(real m, constant_type<real> g = G)
    {
        return static_cast<real>(g * m);
    }

    /**
     * Acceleration toward the source, a = Gm d / s³, where d = source − target.
     * Coincident bodies need nonzero softening.
     */
    template<math::Real real>
    [[nodiscard]] constexpr Vec3<real> softened_accel(real m, real ix, real iy, real iz,
            real jx, real jy, real jz, real softening, constant_type<real> g = G)
    {
        real dx { jx - ix };
        real dy { jy - iy };
        real dz { jz - iz };

        real s { softened_distance(dx, dy, dz, softening) };
        if (math::numeric::zero(s))
            throw std::domain_error("Softened distance must be nonzero");

        const real scale = gravitational_parameter(m, g) / (s * s * s);

        return {scale * dx, scale * dy, scale * dz};
    }

    /** Pair potential energy, U = −Gmᵢmⱼ / s for softened distance s > 0. */
    template<math::Real real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj, real r_epsilon,
            constant_type<real> g = G)
    {
        detail::check_separation(r_epsilon);

        real mu { gravitational_parameter(mj, g) };
        return -mi * (mu / r_epsilon);
    }

    /** Squared escape speed, 2Gm / s for softened distance s > 0. */
    template<math::Real real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, real r_epsilon,
            constant_type<real> g = G)
    {
        detail::check_separation(r_epsilon);

        real mu { gravitational_parameter(m, g) };
        return real{2} * (mu / r_epsilon);
    }

    /** Use the planar displacement length as r. */
    template<math::Real real>
    [[nodiscard]] constexpr real accel_mag(real m, const Vec2<real>& displacement,
            constant_type<real> g = G)
    {
        return accel_mag(m, math::vec::magnitude(displacement), g);
    }

    /** Use the spatial displacement length as r. */
    template<math::Real real>
    [[nodiscard]] constexpr real accel_mag(real m, const Vec3<real>& displacement,
            constant_type<real> g = G)
    {
        return accel_mag(m, math::vec::magnitude(displacement), g);
    }

    /** Planar separation with dz = 0. */
    template<math::Real real>
    constexpr real softened_distance_squared(const Vec2<real>& displacement, real softening)
    {
        const auto& [dx, dy] = displacement;
        return softened_distance_squared(dx, dy, real{0}, softening);
    }

    /** Squared softened length of the displacement. */
    template<math::Real real>
    constexpr real softened_distance_squared(const Vec3<real>& displacement, real softening)
    {
        const auto& [dx, dy, dz] = displacement;
        return softened_distance_squared(dx, dy, dz, softening);
    }

    /** Softened length in the xy-plane. */
    template<math::Real real>
    constexpr real softened_distance(const Vec2<real>& displacement, real softening)
    {
        const auto& [dx, dy] = displacement;
        return softened_distance(dx, dy, real{0}, softening);
    }

    /** Softened length in three dimensions. */
    template<math::Real real>
    constexpr real softened_distance(const Vec3<real>& displacement, real softening)
    {
        const auto& [dx, dy, dz] = displacement;
        return softened_distance(dx, dy, dz, softening);
    }

    /** Planar acceleration toward the source of mass m. */
    template<math::Real real>
    [[nodiscard]] constexpr Vec2<real> softened_accel(real m, const Vec2<real>& target,
            const Vec2<real>& source, real softening, constant_type<real> g = G)
    {
        const auto& [target_x, target_y] = target;
        const auto& [source_x, source_y] = source;
        const auto [ax, ay, az] = softened_accel(m, target_x, target_y, real{0},
                source_x, source_y, real{0}, softening, g);
        return {ax, ay};
    }

    /** Spatial acceleration toward the source of mass m. */
    template<math::Real real>
    [[nodiscard]] constexpr Vec3<real> softened_accel(real m, const Vec3<real>& target,
            const Vec3<real>& source, real softening, constant_type<real> g = G)
    {
        const auto& [target_x, target_y, target_z] = target;
        const auto& [source_x, source_y, source_z] = source;
        return softened_accel(m, target_x, target_y, target_z,
                source_x, source_y, source_z, softening, g);
    }

    /** Pair energy using the softened planar distance. */
    template<math::Real real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
            const Vec2<real>& displacement, real softening, constant_type<real> g = G)
    {
        return gravitational_potential_energy(mi, mj, softened_distance(displacement, softening), g);
    }

    /** Pair energy using the softened spatial distance. */
    template<math::Real real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
            const Vec3<real>& displacement, real softening, constant_type<real> g = G)
    {
        return gravitational_potential_energy(mi, mj, softened_distance(displacement, softening), g);
    }

    /** Squared escape speed using the softened planar distance. */
    template<math::Real real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, const Vec2<real>& displacement, real softening,
            constant_type<real> g = G)
    {
        return escape_velocity_squared(m, softened_distance(displacement, softening), g);
    }

    /** Squared escape speed using the softened spatial distance. */
    template<math::Real real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, const Vec3<real>& displacement, real softening,
            constant_type<real> g = G)
    {
        return escape_velocity_squared(m, softened_distance(displacement, softening), g);
    }
}
