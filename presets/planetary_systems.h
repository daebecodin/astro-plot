#pragma once

#include "bodies.h"
#include "orbits.h"
#include "particle/particle_batch.h"

#include <span>

namespace astro::presets
{
    namespace detail
    {
        /** Satellite order determines the IDs assigned after each primary. */
        inline const particle::orbital_body<> earth_satellites[] =
        {
            {bodies::moon, orbits::moon}
        };

        inline const particle::orbital_body<> mars_satellites[] =
        {
            {bodies::phobos, orbits::phobos},
            {bodies::deimos, orbits::deimos}
        };

        inline const particle::orbital_body<> jupiter_satellites[] =
        {
            {bodies::io, orbits::io},
            {bodies::europa, orbits::europa},
            {bodies::ganymede, orbits::ganymede},
            {bodies::callisto, orbits::callisto}
        };

        inline const particle::orbital_body<> saturn_satellites[] =
        {
            {bodies::mimas, orbits::mimas},
            {bodies::enceladus, orbits::enceladus},
            {bodies::tethys, orbits::tethys},
            {bodies::dione, orbits::dione},
            {bodies::rhea, orbits::rhea},
            {bodies::titan, orbits::titan},
            {bodies::iapetus, orbits::iapetus}
        };

        inline const particle::orbital_body<> uranus_satellites[] =
        {
            {bodies::miranda, orbits::miranda},
            {bodies::ariel, orbits::ariel},
            {bodies::umbriel, orbits::umbriel},
            {bodies::titania, orbits::titania},
            {bodies::oberon, orbits::oberon}
        };

        inline const particle::orbital_body<> neptune_satellites[] =
        {
            {bodies::triton, orbits::triton},
            {bodies::nereid, orbits::nereid}
        };

        inline const particle::orbital_body<> pluto_satellites[] =
        {
            {bodies::charon, orbits::charon},
            {bodies::styx, orbits::styx},
            {bodies::nix, orbits::nix},
            {bodies::kerberos, orbits::kerberos},
            {bodies::hydra, orbits::hydra}
        };

        /** Start in the primary's frame and insert the satellites as one collection. */
        inline particle::particle_batch<> make_subsystem(
            const particle::body_properties& primary,
            std::span<const particle::orbital_body<>> satellites, unit_system scales)
        {
            particle::particle_batch<> system(scales, primary);
            if (!satellites.empty())
                system.add(satellites);
            return system;
        }
    }

    [[nodiscard]] inline particle::particle_batch<> mercury_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::mercury, {}, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> venus_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::venus, {}, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> earth_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::earth, detail::earth_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> mars_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::mars, detail::mars_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> jupiter_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::jupiter, detail::jupiter_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> saturn_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::saturn, detail::saturn_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> uranus_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::uranus, detail::uranus_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> neptune_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::neptune, detail::neptune_satellites, scales);
    }

    [[nodiscard]] inline particle::particle_batch<> pluto_system(
        unit_system scales = units::astronomical)
    {
        return detail::make_subsystem(bodies::pluto, detail::pluto_satellites, scales);
    }
}
