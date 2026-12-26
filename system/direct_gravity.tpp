#pragma once

#include "direct_gravity.h"
#include "math/numerical.h"
#include "math/vec.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace astro::nbody
{
    namespace detail
    {
        /** Clearing the output must leave both the positions and the source masses intact. */
        template<math::floating_point real>
        void check_aliases(const vec3_soa<real>& positions, std::span<const real> masses,
                           const vec3_soa<real>& acceleration)
        {
            const auto n = positions.size();
            auto& [ax, ay, az] = acceleration;
            const bool aliases_input = &positions == &acceleration ||
                (n != 0 && (masses.data() == ax.data() || masses.data() == ay.data()
                            || masses.data() == az.data()));
            if (aliases_input)
                throw std::invalid_argument(
                    "Acceleration storage must be separate from gravity inputs");
        }

        /** Each particle index must address one mass and three components in both fields. */
        template<math::floating_point real>
        void check_storage(const vec3_soa<real>& positions, std::span<const real> masses,
                           const vec3_soa<real>& acceleration)
        {
            const auto n = positions.size();
            const bool compatible = equal_dimensions(positions) && equal_dimensions(acceleration)
                                 && masses.size() == n && acceleration.size() == n;
            if (!compatible)
                throw std::invalid_argument(
                    "Gravity requires matching positions, masses and accelerations");
            check_aliases(positions, masses, acceleration);
        }

        /** Zero mass is valid for tracers. Reject invalid sources before clearing the output. */
        template<math::floating_point real>
        void check_sources(const vec3_soa<real>& positions, std::span<const real> masses)
        {
            const auto n = positions.size();
            for (std::size_t i = 0; i < n; ++i)
            {
                const bool valid = numeric::nonnegative_finite(masses[i])
                                && numeric::finite(positions.at(i));
                if (!valid)
                    throw std::invalid_argument(
                        "Gravity requires finite positions and finite nonnegative masses");
            }
        }

        /** Square the softening length once in the precision used for pair calculations. */
        template<math::floating_point real>
        math::grav::constant_type<real> checked_softening_squared(math::grav::constant_type<real> G,
                                                                  real softening)
        {
            if (!numeric::positive_finite(G))
                throw std::invalid_argument("G must be positive and finite");
            return math::grav::checked_softening_squared(
                static_cast<math::grav::constant_type<real>>(softening));
        }

        /** A reused derivative buffer may still contain the previous stage’s acceleration. */
        template<math::floating_point real>
        void clear_acceleration(vec3_soa<real>& acceleration)
        {
            auto& [ax, ay, az] = acceleration;
            std::ranges::fill(ax, real{0});
            std::ranges::fill(ay, real{0});
            std::ranges::fill(az, real{0});
        }

        /** Both bodies share G / (dx² + dy² + dz² + ε²)^(3/2). Zero separation needs softening. */
        template<math::floating_point real>
        real pair_scale(real dx, real dy, real dz, real G, real eps2)
        {
            const real r2 = math::vec::squared_magnitude(dx, dy, dz) + eps2;
            const bool singular = numeric::zero(r2);
            if (singular)
                throw std::domain_error("Singular gravitational interaction");
            return G / (r2 * std::sqrt(r2));
        }

        /** The displacement points from i to j, so the two updates have opposite signs. */
        template<math::floating_point real, math::floating_point calc>
        void apply_pair(vec3_soa<real>& acceleration, std::size_t i, std::size_t j,
                        calc ai, calc aj, calc dx, calc dy, calc dz)
        {
            auto& [ax, ay, az] = acceleration;
            ax[i] += ai * dx;
            ay[i] += ai * dy;
            az[i] += ai * dz;
            ax[j] -= aj * dx;
            ay[j] -= aj * dy;
            az[j] -= aj * dz;
        }

        /** Each acceleration depends on the other mass. A tracer feels gravity without exerting it. */
        template<math::floating_point real>
        void accumulate_pair(const vec3_soa<real>& positions, std::span<const real> masses,
                             vec3_soa<real>& acceleration, std::size_t i, std::size_t j,
                             math::grav::constant_type<real> G,
                             math::grav::constant_type<real> eps2)
        {
            using calc = math::grav::constant_type<real>;
            const auto& [x, y, z] = positions;
            const calc dx = static_cast<calc>(x[j]) - x[i];
            const calc dy = static_cast<calc>(y[j]) - y[i];
            const calc dz = static_cast<calc>(z[j]) - z[i];
            const calc scale = pair_scale(dx, dy, dz, G, eps2);
            apply_pair(acceleration, i, j, scale * masses[j], scale * masses[i], dx, dy, dz);
        }
    }

    /** Visit j > i so each unordered pair contributes once and self-interactions are skipped. */
    template<math::floating_point real>
    void direct_acceleration(const vec3_soa<real>& positions,
                             std::span<const real> masses,
                             vec3_soa<real>& acceleration,
                             math::grav::constant_type<real> G,
                             real softening)
    {
        detail::check_storage(positions, masses, acceleration);
        const auto eps2 = detail::checked_softening_squared(G, softening);
        detail::check_sources(positions, masses);
        detail::clear_acceleration(acceleration);
        for (std::size_t i = 0; i < positions.size(); ++i)
            for (std::size_t j = i + 1; j < positions.size(); ++j)
                detail::accumulate_pair(positions, masses, acceleration, i, j, G, eps2);
    }
}
