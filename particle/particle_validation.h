/** @file */
#pragma once

#include "particle.h"
#include "math/physical_validation.h"

namespace astro::particle
{
    /** Require finite coordinates and finite, nonnegative mass and radius. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool valid_particle(const particle<real>& body) noexcept
    {
        const auto& [name, mass, radius, position, velocity] = body;
        return math::physical::valid_mass(mass)
            && math::physical::valid_radius(radius)
            && numeric::finite(position)
            && numeric::finite(velocity);
    }
}
