# Presets

Include `astro.h` and use `astro::presets`. Each call builds a fresh batch. The
astronomical presets default to `units::astronomical` and accept any named physical
unit system. Use the same units for a subsystem and its destination.

```cpp
using namespace astro;

auto planets = presets::solar_system();
auto moons = presets::solar_system({.moons = true}, units::si);
auto earth = presets::earth_system(units::si);
earth.add({"Probe", 0}, {.orbital_period = hours(12)});

particle_batch custom(units::astronomical, presets::bodies::sun);
custom.add(presets::bodies::earth, presets::orbits::earth);
custom.add(presets::jupiter_system(), presets::orbits::jupiter);
```

The Sun or the standalone planet starts at rest at the origin and remains the default
primary for further additions. To center the whole batch, use
`make_system(batch, {.shift_to_barycentric_frame = true})`. The
[subsystem hierarchy](architecture.md#orbital-subsystems) only affects initialization.

## Solar system selection

| moons | dwarf_planets | Bodies |
|---|---|---|
| false | false | 9 — Sun and eight planets |
| true | false | 30 — adds 21 moons |
| false | true | 14 — adds Ceres, Pluto, Haumea, Makemake and Eris |
| true | true | 40 — includes the 21 planetary moons and five moons of Pluto |

| Standalone preset | Included satellites in insertion order |
|---|---|
| `mercury_system()`, `venus_system()` | None |
| `earth_system()` | Moon |
| `mars_system()` | Phobos, Deimos |
| `jupiter_system()` | Io, Europa, Ganymede, Callisto |
| `saturn_system()` | Mimas, Enceladus, Tethys, Dione, Rhea, Titan, Iapetus |
| `uranus_system()` | Miranda, Ariel, Umbriel, Titania, Oberon |
| `neptune_system()` | Triton, Nereid |
| `pluto_system()` | Charon, Styx, Nix, Kerberos, Hydra |

## Binary

`presets::binary()` calls `add_binary` with two masses of 0.5, unit separation and
normalized G = 1. The circular pair has period 2π and starts in its barycentric
frame without a default primary. Override the bodies, relative orbit and units in
the same order as below.

```cpp
auto pair = presets::binary(
    {"A", solar_masses(2)}, {"B", solar_masses(1)},
    {.eccentricity = 0.3, .orbital_period = years(5)},
    units::astronomical);
```

## Data and limits

The fixed [orbital elements](../presets/orbits.h) use the
[JPL Horizons API](https://ssd-api.jpl.nasa.gov/doc/horizons.html) at JD 2451545.0
TDB, in the ecliptic of J2000. The queries use ELEMENTS, KM-S and geometric
coordinates. Astro converts the inclination, ascending node, argument of periapsis
and true anomaly from degrees to radians. No network access is needed at runtime.

Planetary system barycenters (targets 1–9) and small bodies (1, 136108, 136472
and 136199 with a semicolon suffix) use the Sun as center. Satellites use the
center of their planet. For example, compare the
[Moon relative to Earth](https://ssd.jpl.nasa.gov/api/horizons.api?format=text&COMMAND=301&CENTER=500%40399&EPHEM_TYPE=ELEMENTS&TLIST=2451545&CSV_FORMAT=YES)
and the [Earth–Moon barycenter relative to the Sun](https://ssd.jpl.nasa.gov/api/horizons.api?format=text&COMMAND=3&CENTER=500%4010&EPHEM_TYPE=ELEMENTS&TLIST=2451545&CSV_FORMAT=YES).

The [body catalog](../presets/bodies.h) uses gravitational parameters and radii
from Horizons physical summaries, [JPL satellite data](https://ssd.jpl.nasa.gov/sats/phys_par/)
and [JPL gravitational parameters](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/pck/gm_de440.tpc).
Astro converts GM to the selected mass scale. Nereid is a massless tracer.
Styx and Kerberos use the small nominal GM estimates from Horizons.
Makemake uses an estimated mass of 2.7 × 10²¹ kg and an approximate
[NASA radius](https://science.nasa.gov/dwarf-planets/makemake/). Single radii
approximate the shapes of [Haumea](https://www.sciencedirect.com/science/article/pii/S0019103518304159)
and [Eris](https://www.nature.com/articles/nature10550).

These are reproducible initial conditions for examples and solver tests. The
same outer elements are used with and without moons. Velocities depend on the
included masses, so omitting moons changes the reconstructed state. The model
uses Newtonian gravity and selected bodies. For date-specific predictions,
validate against an ephemeris and check convergence for the shortest moon orbit.
