/* Gravity defaults to SI units. Supply G explicitly for other unit systems. */
#pragma once

#include "coordinates.h"
#include "constants.h"
#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cassert>
#include <cmath>
#include <span>
#include <stdexcept>
#include <type_traits>

namespace astro::math::grav
{
    namespace detail
    {
        template<floating_point real>
        constexpr void check_separation(real r_epsilon)
        {
            if (!numeric::positive(r_epsilon))
                throw std::domain_error("Softened distance must be positive");
        }
    }

    /* universal gravitational constant */
    inline constexpr double G = astro::constants::G;

    /** Keep the SI constant at its original precision or the wider simulation precision. */
    template<math::floating_point real>
    using constant_type = std::common_type_t<real, double>;

    /** Point-mass acceleration magnitude, Gm / r² for r > 0. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real accel_mag(real m, real r, constant_type<real> g = G)
    {
        assert(numeric::positive(r));
        real inv_r_squared = numeric::inv_square(r);
        return static_cast<real>(g * m * inv_r_squared);
    }

    /** Square the softening length after checking it is finite and nonnegative. */
    template<math::floating_point real>
    constexpr real checked_softening_squared(real softening)
    {
        if (!math::physical::valid_softening(softening))
            throw std::invalid_argument("Softening must be finite and nonnegative");

        return softening * softening;
    }

    /** Squared softened separation, s² = dx² + dy² + dz² + ε². */
    template<math::floating_point real>
    constexpr real softened_distance_squared(real dx, real dy, real dz, real softening)
    {
        real distance_squared { math::vec::squared_magnitude(dx, dy, dz) };
        real softening_squared { checked_softening_squared(softening) };

        return distance_squared + softening_squared;
    }

    /** Softened separation, s = √(r² + ε²). */
    template<math::floating_point real>
    constexpr real softened_distance(real dx, real dy, real dz, real softening)
    {
        return std::sqrt(softened_distance_squared(dx, dy, dz, softening));
    }

    /** Gravitational parameter, μ = Gm. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real gravitational_parameter(real m, constant_type<real> g = G)
    {
        return static_cast<real>(g * m);
    }

    /** Relative two-body motion uses μ = G(M + m). Require G to preserve the (m, G) call. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real gravitational_parameter(real M, real m, constant_type<real> g)
    {
        const auto total = static_cast<constant_type<real>>(M) + m;
        return numeric::checked_cast<real>(gravitational_parameter(total, g));
    }

    /**
     * Acceleration toward the source, a = Gm d / s³, where d = source − target.
     * Coincident bodies need nonzero softening.
     */
    template<math::floating_point real>
    [[nodiscard]] constexpr vec3<real> softened_accel(real m, real ix, real iy, real iz,
            real jx, real jy, real jz, real softening, constant_type<real> g = G)
    {
        real dx { jx - ix };
        real dy { jy - iy };
        real dz { jz - iz };

        real s { softened_distance(dx, dy, dz, softening) };
        if (numeric::zero(s))
            throw std::domain_error("Softened distance must be nonzero");

        const real scale = gravitational_parameter(m, g) / (s * s * s);

        return {scale * dx, scale * dy, scale * dz};
    }

    /** Pair potential energy, U = −Gmᵢmⱼ / s for softened distance s > 0. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj, real r_epsilon,
            constant_type<real> g = G)
    {
        detail::check_separation(r_epsilon);

        real mu { gravitational_parameter(mj, g) };
        return -mi * (mu / r_epsilon);
    }

    /** Squared escape speed, 2Gm / s for softened distance s > 0. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, real r_epsilon,
            constant_type<real> g = G)
    {
        detail::check_separation(r_epsilon);

        real mu { gravitational_parameter(m, g) };
        return real{2} * (mu / r_epsilon);
    }

    /** Use the planar displacement length as r. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real accel_mag(real m, const vec2<real>& displacement,
            constant_type<real> g = G)
    {
        return accel_mag(m, math::vec::magnitude(displacement), g);
    }

    /** Use the spatial displacement length as r. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real accel_mag(real m, const vec3<real>& displacement,
            constant_type<real> g = G)
    {
        return accel_mag(m, math::vec::magnitude(displacement), g);
    }

    /** Planar separation with dz = 0. */
    template<math::floating_point real>
    constexpr real softened_distance_squared(const vec2<real>& displacement, real softening)
    {
        const auto& [dx, dy] = displacement;
        return softened_distance_squared(dx, dy, real{0}, softening);
    }

    /** Squared softened length of the displacement. */
    template<math::floating_point real>
    constexpr real softened_distance_squared(const vec3<real>& displacement, real softening)
    {
        const auto& [dx, dy, dz] = displacement;
        return softened_distance_squared(dx, dy, dz, softening);
    }

    /** Softened length in the xy-plane. */
    template<math::floating_point real>
    constexpr real softened_distance(const vec2<real>& displacement, real softening)
    {
        const auto& [dx, dy] = displacement;
        return softened_distance(dx, dy, real{0}, softening);
    }

    /** Softened length in three dimensions. */
    template<math::floating_point real>
    constexpr real softened_distance(const vec3<real>& displacement, real softening)
    {
        const auto& [dx, dy, dz] = displacement;
        return softened_distance(dx, dy, dz, softening);
    }

    /** Planar acceleration toward the source of mass m. */
    template<math::floating_point real>
    [[nodiscard]] constexpr vec2<real> softened_accel(real m, const vec2<real>& target,
            const vec2<real>& source, real softening, constant_type<real> g = G)
    {
        const auto& [target_x, target_y] = target;
        const auto& [source_x, source_y] = source;
        const auto [ax, ay, az] = softened_accel(m, target_x, target_y, real{0},
                source_x, source_y, real{0}, softening, g);
        return {ax, ay};
    }

    /** Spatial acceleration toward the source of mass m. */
    template<math::floating_point real>
    [[nodiscard]] constexpr vec3<real> softened_accel(real m, const vec3<real>& target,
            const vec3<real>& source, real softening, constant_type<real> g = G)
    {
        const auto& [target_x, target_y, target_z] = target;
        const auto& [source_x, source_y, source_z] = source;
        return softened_accel(m, target_x, target_y, target_z,
                source_x, source_y, source_z, softening, g);
    }

    /** Pair energy using the softened planar distance. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
            const vec2<real>& displacement, real softening, constant_type<real> g = G)
    {
        return gravitational_potential_energy(mi, mj,
                softened_distance(displacement, softening), g);
    }

    /** Pair energy using the softened spatial distance. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
            const vec3<real>& displacement, real softening, constant_type<real> g = G)
    {
        return gravitational_potential_energy(mi, mj,
                softened_distance(displacement, softening), g);
    }

    namespace detail
    {
        /** Use the same pair law for planar and spatial positions. */
        template<floating_point calc>
        constexpr calc separation(const auto& a, const auto& b, calc softening)
        {
            const auto delta = [](auto end, auto start) { return static_cast<calc>(end) - start; };
            if constexpr (requires { a.z; })
            {
                const auto& [ax, ay, az] = a;
                const auto& [bx, by, bz] = b;
                return softened_distance(delta(bx, ax), delta(by, ay), delta(bz, az), softening);
            }
            else
            {
                const auto& [ax, ay] = a;
                const auto& [bx, by] = b;
                return softened_distance(delta(bx, ax), delta(by, ay), calc{}, softening);
            }
        }

        /** Each pair contributes once. Zero-mass tracers contribute no binding energy. */
        template<floating_point real>
        constexpr real potential(std::span<const real> masses, const auto& positions,
                                 real softening, constant_type<real> g)
        {
            math::detail::check_size(masses.size(), positions.size());
            if (!physical::valid_gravitational_constant(g) || !physical::valid_softening(softening))
                throw std::invalid_argument("Invalid gravity settings");
            for (std::size_t i = 0; i < masses.size(); ++i)
                if (!physical::valid_mass(masses[i]) || !numeric::finite(positions[i]))
                    throw std::invalid_argument("Invalid particle mass or position");

            using calc = constant_type<real>;
            calc sum{}, correction{};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                if (numeric::zero(masses[i]))
                    continue;
                const auto a = positions[i];
                for (std::size_t j = i + 1; j < masses.size(); ++j)
                {
                    if (numeric::zero(masses[j]))
                        continue;
                    const calc r = separation<calc>(a, positions[j], softening);
                    const calc pair = gravitational_potential_energy<calc>(
                        masses[i], masses[j], r, g);
                    numeric::detail::compensated_add(pair, sum, correction);
                }
            }
            return static_cast<real>(sum + correction);
        }
    }

    /** U = −G Σᵢ<ⱼ mᵢmⱼ / √(|rⱼ − rᵢ|² + ε²). */
    template<soa Field>
    [[nodiscard]] constexpr auto gravitational_potential_energy(
        std::span<const coordinate_type<Field>> masses, const Field& positions,
        coordinate_type<Field> softening = 0, constant_type<coordinate_type<Field>> g = G)
    {
        return detail::potential(masses, math::detail::vectors(positions), softening, g);
    }

    /** The same exact pair sum for contiguous vectors. */
    template<floating_point real, typename Vector>
        requires (std::same_as<Vector, vec2<real>> || std::same_as<Vector, vec3<real>>)
    [[nodiscard]] constexpr real gravitational_potential_energy(
        std::span<const real> masses, std::span<const Vector> positions,
        std::type_identity_t<real> softening = 0, constant_type<real> g = G)
    {
        return detail::potential(masses, positions, softening, g);
    }

    /** Squared escape speed using the softened planar distance. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, const vec2<real>& displacement,
                                                         real softening, constant_type<real> g = G)
    {
        return escape_velocity_squared(m, softened_distance(displacement, softening), g);
    }

    /** Squared escape speed using the softened spatial distance. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real escape_velocity_squared(real m, const vec3<real>& displacement,
                                                         real softening, constant_type<real> g = G)
    {
        return escape_velocity_squared(m, softened_distance(displacement, softening), g);
    }
}
