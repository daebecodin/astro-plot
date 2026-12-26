#pragma once

#include "particle/particle_batch.h"

namespace astro::presets
{
    /** The default circular binary has unit separation, total mass one and period 2π. */
    [[nodiscard]] inline particle::particle_batch<> binary(
        const particle::body_properties& first = {"A", 0.5},
        const particle::body_properties& second = {"B", 0.5},
        const math::orbit::orbital_elements<double, length_input>& orbit = {.semi_major_axis = 1},
        unit_system scales = units::normalized())
    {
        particle::particle_batch<> system(scales);
        system.add_binary(first, second, orbit);
        return system;
    }
}
