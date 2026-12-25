/** @file particle_validation.h
 * @brief Validate initial conditions independently of batch storage.
 */
#pragma once

#include "particle.h"
#include "math/physical_validation.h"

namespace particle
{
    /// Require finite coordinates and finite, nonnegative mass and radius.
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_particle(const Particle<real>& body) noexcept
    {
        const auto& [name, mass, radius, position, velocity] = body;
        return math::physical::valid_mass(mass)
            && math::physical::valid_radius(radius)
            && math::numeric::finite(position)
            && math::numeric::finite(velocity);
    }
}
