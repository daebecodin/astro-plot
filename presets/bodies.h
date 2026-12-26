#pragma once

#include "particle/particle.h"

namespace astro::presets::bodies
{
    /** JPL GM in km³/s² and radius in km. See doc/presets.md for sources and estimates. */
    namespace detail
    {
        inline particle::body_properties body(const char* name, double gm, double radius)
        {
            return {name, earth_masses(gm * 1e9 / constants::earth_gm), kilometers(radius)};
        }
    }

    inline const auto sun = detail::body("Sun", 132712440041.93938, 695700);
    inline const auto mercury = detail::body("Mercury", 22031.86855, 2439.4);
    inline const auto venus = detail::body("Venus", 324858.592, 6051.84);
    inline const auto earth = detail::body("Earth", 398600.435436, 6371.01);
    inline const auto mars = detail::body("Mars", 42828.375662, 3389.92);
    inline const auto jupiter = detail::body("Jupiter", 126686531.9, 69911);
    inline const auto saturn = detail::body("Saturn", 37931206.234, 58232);
    inline const auto uranus = detail::body("Uranus", 5793950.6103, 25362);
    inline const auto neptune = detail::body("Neptune", 6835099.97, 24624);
    inline const auto pluto = detail::body("Pluto", 869.326, 1188.3);
    inline const auto ceres = detail::body("Ceres", 62.62889, 469.7);
    inline const auto haumea = detail::body("Haumea", 265.6, 798);
    /* Approximate mass in kg. */
    inline const particle::body_properties makemake{
        "Makemake", {2.7e21, units::kilogram}, kilometers(715)};
    inline const auto eris = detail::body("Eris", 1098.9, 1163);

    inline const auto moon = detail::body("Moon", 4902.800, 1737.4);

    inline const auto phobos = detail::body("Phobos", 0.0007087, 11.08);
    inline const auto deimos = detail::body("Deimos", 0.0000962, 6.2);

    inline const auto io = detail::body("Io", 5959.91547, 1821.49);
    inline const auto europa = detail::body("Europa", 3202.71210, 1560.80);
    inline const auto ganymede = detail::body("Ganymede", 9887.83275, 2631.20);
    inline const auto callisto = detail::body("Callisto", 7179.28340, 2410.30);

    inline const auto mimas = detail::body("Mimas", 2.50349, 198.20);
    inline const auto enceladus = detail::body("Enceladus", 7.21037, 252.10);
    inline const auto tethys = detail::body("Tethys", 41.21353, 531.10);
    inline const auto dione = detail::body("Dione", 73.11607, 561.40);
    inline const auto rhea = detail::body("Rhea", 153.94175, 763.50);
    inline const auto titan = detail::body("Titan", 8978.13710, 2574.76);
    inline const auto iapetus = detail::body("Iapetus", 120.51511, 734.30);

    inline const auto miranda = detail::body("Miranda", 4.3, 235.8);
    inline const auto ariel = detail::body("Ariel", 83.5, 578.9);
    inline const auto umbriel = detail::body("Umbriel", 85.1, 584.7);
    inline const auto titania = detail::body("Titania", 226.9, 788.9);
    inline const auto oberon = detail::body("Oberon", 205.3, 761.4);

    inline const auto triton = detail::body("Triton", 1428.49546, 1352.60);
    inline const auto nereid = detail::body("Nereid", 0.00000, 170.00);

    inline const auto charon = detail::body("Charon", 106.1, 606.0);
    inline const auto styx = detail::body("Styx", 0.0000405, 5.2);
    inline const auto nix = detail::body("Nix", 0.0015, 18.0);
    inline const auto kerberos = detail::body("Kerberos", 0.00006038, 6.0);
    inline const auto hydra = detail::body("Hydra", 0.0020, 18.5);
}
