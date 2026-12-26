#pragma once

#include "planetary_systems.h"

namespace astro::presets
{
    struct solar_system_options
    {
        bool moons = false;
        bool dwarf_planets = false;
    };

    /** Keep the Sun as primary. Each outer orbit places one body or a group barycenter. */
    [[nodiscard]] inline particle::particle_batch<> solar_system(
        solar_system_options options = {}, unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::sun);
        const auto add = [&](const auto& planet, const auto& orbit, auto build)
        {
            if (options.moons)
                system.add(build(scales), orbit);
            else
                system.add(planet, orbit);
        };

        system.add(bodies::mercury, orbits::mercury);
        system.add(bodies::venus, orbits::venus);
        add(bodies::earth, orbits::earth, earth_system);
        add(bodies::mars, orbits::mars, mars_system);
        add(bodies::jupiter, orbits::jupiter, jupiter_system);
        add(bodies::saturn, orbits::saturn, saturn_system);
        add(bodies::uranus, orbits::uranus, uranus_system);
        add(bodies::neptune, orbits::neptune, neptune_system);

        if (options.dwarf_planets)
        {
            system.add(bodies::ceres, orbits::ceres);
            add(bodies::pluto, orbits::pluto, pluto_system);
            system.add(bodies::haumea, orbits::haumea);
            system.add(bodies::makemake, orbits::makemake);
            system.add(bodies::eris, orbits::eris);
        }
        return system;
    }
}
