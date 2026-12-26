#pragma once

#include "planetary_systems.h"

#include <span>

namespace astro::presets
{
    struct solar_system_options
    {
        bool moons = false;
        bool dwarf_planets = false;
    };

    namespace detail
    {
        struct planet_definition
        {
            const particle::body_properties& body;
            const math::orbit::orbital_elements<double, length_input>& orbit;
            std::span<const particle::orbital_body<>> satellites{};
        };

        inline constexpr planet_definition planets[] =
        {
            {bodies::mercury, orbits::mercury},
            {bodies::venus, orbits::venus},
            {bodies::earth, orbits::earth, earth_satellites},
            {bodies::mars, orbits::mars, mars_satellites},
            {bodies::jupiter, orbits::jupiter, jupiter_satellites},
            {bodies::saturn, orbits::saturn, saturn_satellites},
            {bodies::uranus, orbits::uranus, uranus_satellites},
            {bodies::neptune, orbits::neptune, neptune_satellites}
        };

        inline constexpr planet_definition dwarf_planets[] =
        {
            {bodies::ceres, orbits::ceres},
            {bodies::pluto, orbits::pluto, pluto_satellites},
            {bodies::haumea, orbits::haumea},
            {bodies::makemake, orbits::makemake},
            {bodies::eris, orbits::eris}
        };

        /** A subsystem's outer orbit places its barycenter relative to the Sun. */
        inline void add_planets(particle::particle_batch<>& system,
                                std::span<const planet_definition> planets,
                                bool include_satellites)
        {
            const auto scales = system.units().value_or(units::si);
            for (const auto& [body, orbit, satellites] : planets)
            {
                if (include_satellites && !satellites.empty())
                    system.add(make_subsystem(body, satellites, scales), orbit);
                else
                    system.add(body, orbit);
            }
        }
    }

    /** Keep the Sun as the default primary for further additions. */
    [[nodiscard]] inline particle::particle_batch<> solar_system(
        solar_system_options options = {}, unit_system scales = units::astronomical)
    {
        const auto [include_satellites, dwarf_planets] = options;
        particle::particle_batch<> system(scales, bodies::sun);

        detail::add_planets(system, detail::planets, include_satellites);
        if (dwarf_planets)
            detail::add_planets(system, detail::dwarf_planets, include_satellites);

        return system;
    }
}
