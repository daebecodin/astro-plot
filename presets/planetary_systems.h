#pragma once

#include "bodies.h"
#include "orbits.h"
#include "particle/particle_batch.h"

namespace astro::presets
{
    /* Each system starts in the planet's frame with the planet as default primary. */
    [[nodiscard]] inline particle::particle_batch<> mercury_system(
        unit_system scales = units::astronomical)
    {
        return {scales, bodies::mercury};
    }

    [[nodiscard]] inline particle::particle_batch<> venus_system(
        unit_system scales = units::astronomical)
    {
        return {scales, bodies::venus};
    }

    [[nodiscard]] inline particle::particle_batch<> earth_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::earth);
        system.add(bodies::moon, orbits::moon);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> mars_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::mars);
        system.add(bodies::phobos, orbits::phobos);
        system.add(bodies::deimos, orbits::deimos);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> jupiter_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::jupiter);
        system.add(bodies::io, orbits::io);
        system.add(bodies::europa, orbits::europa);
        system.add(bodies::ganymede, orbits::ganymede);
        system.add(bodies::callisto, orbits::callisto);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> saturn_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::saturn);
        system.add(bodies::mimas, orbits::mimas);
        system.add(bodies::enceladus, orbits::enceladus);
        system.add(bodies::tethys, orbits::tethys);
        system.add(bodies::dione, orbits::dione);
        system.add(bodies::rhea, orbits::rhea);
        system.add(bodies::titan, orbits::titan);
        system.add(bodies::iapetus, orbits::iapetus);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> uranus_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::uranus);
        system.add(bodies::miranda, orbits::miranda);
        system.add(bodies::ariel, orbits::ariel);
        system.add(bodies::umbriel, orbits::umbriel);
        system.add(bodies::titania, orbits::titania);
        system.add(bodies::oberon, orbits::oberon);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> neptune_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::neptune);
        system.add(bodies::triton, orbits::triton);
        system.add(bodies::nereid, orbits::nereid);
        return system;
    }

    [[nodiscard]] inline particle::particle_batch<> pluto_system(
        unit_system scales = units::astronomical)
    {
        particle::particle_batch<> system(scales, bodies::pluto);
        system.add(bodies::charon, orbits::charon);
        system.add(bodies::styx, orbits::styx);
        system.add(bodies::nix, orbits::nix);
        system.add(bodies::kerberos, orbits::kerberos);
        system.add(bodies::hydra, orbits::hydra);
        return system;
    }
}
