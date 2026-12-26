# Astro

## Overview

Astro is a computational astrophysics application designed for studying gravitational N-body systems, conducting numerical experiments, and visualizing simulation results through 2D and 3D plots.

The project aims to provide a flexible research environment where users can define initial conditions, select numerical integration methods, record physical quantities, and generate plots suited to their research questions. Potential applications include orbital dynamics, gravitational interactions, conservation studies, and numerical accuracy and performance comparisons.

## Quick start

Include [astro.h](astro.h) for the double-precision aliases and the simulation and analysis APIs.
The optional HDF5 headers remain separate.

```cpp
#include "astro.h"

int main()
{
    using namespace astro;

    particle_batch bodies(units::astronomical);
    bodies.set_primary({.name = "Sun", .mass = 1});
    bodies.add({.name = "Earth", .mass = earth_masses(1)},
               {.semi_major_axis = au(1), .eccentricity = 0.0167});

    auto system = make_system(bodies, {.shift_to_barycentric_frame = true});
    auto sim = make_simulation<adaptive::gr15>(system, days(1));
    auto history = sim.record(years(10), {.save_interval = days(30), .velocities = true});
    auto energy = analysis::total_energy(history);
    return energy.values.empty();
}
```

This illustrative two-body orbit starts at periapsis. All following snippets assume
`using namespace astro;`. For another precision use `astro::ode::fixed<float>` and
`astro::particle::particle_batch<float>`.

### Presets

Each [preset](doc/presets.md) returns an independent, editable particle batch.

```cpp
auto planets = presets::solar_system();  // Sun and eight planets
auto full = presets::solar_system({.moons = true, .dwarf_planets = true});
auto pair = presets::binary();

particle_batch bodies(units::astronomical, presets::bodies::sun);
bodies.add(presets::earth_system(), presets::orbits::earth);
auto system = make_system(bodies, {.shift_to_barycentric_frame = true});
auto sim = make_simulation<adaptive::gr15>(system, hours(1));
sim.solve(days(30));
```

### Units and initialization

Select units before adding particles. Raw coordinates, velocities and timesteps use that
system. Tagged inputs are converted at initialization. The force and integration loops
use ordinary floating-point numbers. A Julian year is exactly 365.25 days.
Astronomical mass units use [IAU 2015 B3 nominal GM](https://arxiv.org/abs/1510.07674).

| Selection | Length | Mass | Time |
|---|---|---|---|
| `units::si` (default) | m | kg | s |
| `units::astronomical` | AU | Solar | Julian year |
| `units::galactic` | kpc | Solar | Myr |
| `units::normalized(G)` | Numerical | Numerical | Numerical |

```cpp
constexpr unit_system custom{
    .length = units::kilometer,
    .mass = units::earth_mass,
    .time = units::day
};
particle_batch lunar(custom);
particle_batch experiment(units::normalized(2.5));
```

The configuration's `.mass` selects the unit shared by all bodies. With the custom system
above, a body with `.mass = 1` has one Earth mass. In `units::astronomical` the same
number means one solar mass. Use `.mass = earth_masses(1)` in body properties to
represent Earth in either system. Astro converts it on insertion and scales G consistently.

For normalized runs, use raw numbers. The default normalized G is 1. Move custom G from
`make_system` to the batch. Force options such as `gravity_solver::barnes_hut` preserve this choice.

`set_primary` accepts new body properties, a Cartesian `body`, or an existing particle ID.
`add(properties, orbit)` uses that primary. `add(id, properties, orbit)` selects a reference
for one insertion. Angles are in radians. The primary moves under gravity like every other
massive particle. Cartesian batches require no primary.

For a bound orbit, you can supply a period in place of the semi-major axis.
For example, `bodies.add({"Probe", 0}, {.orbital_period = days(365.25)})` places
a tracer on a circular orbit about the default primary. Plain numbers use the
batch's time unit. Normalized batches accept only plain numbers.

Use `add(subsystem, orbit)` to place a group such as Earth and the Moon on an orbit
around the default primary. The orbit describes the group's barycenter.
**The subsystem hierarchy exists only during initialization.** Once the simulation
begins, every particle participates in the same N-body gravity calculation.
See [Orbital subsystems](doc/architecture.md#orbital-subsystems) for an example.

By default, `make_system` preserves the supplied frame. Set `.shift_to_barycentric_frame = true`
to subtract the center-of-mass position and velocity once at initialization. The shift
preserves relative states and requires positive total mass. To inspect the shifted batch
before building the system, call `bodies.shift_to_barycentric_frame()` manually instead.

### Recording

```cpp
auto sim = make_simulation<fixed::rk4>(system, hours(12));
auto uniform = sim.record(days(30), {.save_interval = days(1)});
sim.reset();
auto scheduled = sim.record(days(30), {
    .save_times = {hours(6), days(3), days(10)}, .initial = false, .final = false
});
sim.reset();
auto periodic = sim.record_steps(100, {.save_every = 10});
```

Choose one cadence. Scheduled times are absolute. The default saves every accepted step,
which can use significant memory. For continued recording into one destination, reuse a
`recorder` as shown below. Fixed solvers retain the nearest-step policy. Use
`sim.solve(hours(6), ode::endpoint_policy::exact)` to reach an off-grid time.

## Building and testing

The header-only `astro` target requires C++20. Conan 2 can supply GoogleTest and optional HDF5 dependencies. The [recipe](conanfile.py) adapts the [Engine3D Conan starter](https://github.com/engine3d-dev/conan-starter) for a library. Use a Conan profile with C++20 or newer and a local CMake installation.

Standalone builds compile the header checks and tests in strict C++20 mode. Applications linking `astro` can use newer standards. The command below also selects C++20 for Conan host dependencies without changing your global profile. The generated presets require CMake 3.23 or newer.

```sh
conan build . --build=missing -s:h compiler.cppstd=20
ctest --preset conan-release --output-on-failure
```

To enable the optional `astro_hdf5` target and its file round-trip test, run

```sh
conan build . --build=missing -s:h compiler.cppstd=20 -o '&:with_hdf5=True'
ctest --preset conan-release --output-on-failure
```

Conan supplies HighFive 3.1.1, HDF5 1.14.6 and zlib. Add `-o '&:with_tests=False'` to omit GoogleTest. The optional target supplies the [writer](io/hdf5_writer.h) and [reader](io/hdf5_reader.h). For `io/` and `tests/io/`, clangd uses the Conan Release compilation database in `build/Release`.

**Concurrent simulations.** HighFive has [thread-safety limitations](https://highfive-devs.github.io/highfive/) even with a thread-safe HDF5 library. Keep all file operations on one thread per process. See [concurrent output](doc/architecture.md#concurrent-output) for the proposed design.

With system packages, use CMake directly. Both `BUILD_TESTING` and `ASTRO_HDF5` default to off in standalone CMake builds. Enabling HDF5 requires a discoverable HighFive 3 CMake package and its HDF5 dependencies.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Current Development

Astro is a C++20 library for running and recording N-body simulations without a renderer. It supports fixed and adaptive integration, direct and Barnes–Hut gravity, in-memory trajectories and optional HDF5 storage. Conservation diagnostics work on live simulations and saved trajectories. Plotting is planned.

The mathematical modules provide the following operations.

| Module | Current functionality |
|---|---|
| `vec.h` | 2D and 3D vector algebra, normalization, distances, projections and rotations |
| `grav.h` | Newtonian gravitational acceleration, gravitational softening, potential energy and escape velocity |
| `orbit.h` | Orbital properties, eccentricity, orbital energy, period and conversions between Keplerian elements and Cartesian states |
| `mechanics.h` | Energy, momentum, angular momentum and center-of-mass calculations |
| `numerical.h` | Numerical validation, angle conversion, interpolation, root finding and compensated summation |
| `error.h` | Absolute, relative and scaled numerical errors |
| `distribution.h` | Probability sampling and descriptive statistics |

## Numerical Integration

Include `ode/ode.h` to select a solver by family or use its class directly.

```cpp
ode::fixed<double>::rk4 rk(0.01);
ode::embedded<double>::rkf78 solver(0.01);  /* Same type as ode::ode_rkf78<double>. */

solver.initialize(0.0, system->initial_state());
solver.set_tolerances(1e-11, 1e-11);
solver.solve(*system, 10.0);
```

The constructor sets the initial timestep. The first argument to `initialize` is the starting time.
`solve` advances by the requested duration and `get_sol()` returns the last accepted state.

### Fixed-Step Methods

- Forward Euler
- Euler-Cromer
- Leapfrog
- Runge-Kutta 4
- Adams-Bashforth
- WHFast, a Wisdom–Holman symplectic integrator

### Adaptive-Step Methods

- Runge-Kutta-Fehlberg 4(5)
- Dormand-Prince 5(4)
- Runge-Kutta-Fehlberg 7(8)
- Verner 6(5) (nine-stage efficient pair)
- [Gauss–Radau 15](doc/architecture.md#gaussradau-15) for second-order dynamics

### Choosing a GR15 timestep controller

`ode_gr15` defaults to PRS23, the per-body controller used by [REBOUND's IAS15](https://rebound.hanno-rein.de/integrators/ias15/). Choose it for systems with different orbital timescales. Choose `global` to compare against earlier Astro runs using the highest acceleration coefficient.

```cpp
using gr15 = ode::ode_gr15<double>;
gr15 solver(0.01);                           /* prs23 */
gr15 baseline(0.01, gr15::controller::global);
```

Both modes reuse the previous prediction error to improve the next initial guess. See [GR15 usage and settings](doc/architecture.md#gaussradau-15) for tolerance units, retry rules and comparison guidance.

## Particle and System Management

Build the initial conditions with `particle::particle_batch`. Each particle has a stable ID, name, mass, radius, position and velocity. Removing a particle preserves the IDs of the remaining particles. A zero mass represents a tracer.

Use `nbody::make_system(bodies, options)` to validate the batch and transfer ownership to a shared system. The system evaluates gravity at the positions supplied by each solver stage. [Direct summation](system/direct_gravity.tpp) is the default. Set the gravitational scale on the batch with `units::normalized(G)` or choose physical units. Pass softening and force settings through `system_options`. Each simulation owns its solver and tracks its own time.

### Barnes–Hut gravity

For larger particle batches, select [Barnes–Hut](system/barnes_hut.h) when building the system.

```cpp
auto system = nbody::make_system(bodies, {
    .softening = 0.001,
    .gravity = nbody::gravity_solver::barnes_hut,
    .opening_angle = 0.5
});
nbody::simulation sim(system, ode::ode_rk4<double>(0.01));
sim.solve_steps(100);
```

The default opening angle is 0.5. Smaller values open more cells. Zero disables grouping and
evaluates every massive source individually. Summation order can still differ from direct gravity.
Check force errors against direct summation for your particle distribution. The opening angle
controls spatial approximation independently of the integrator's timestep and tolerances.

For standalone force evaluations, keep a tree object to reuse its buffers. Supply a separate
acceleration field with one entry per particle.

```cpp
nbody::barnes_hut<double> tree;
tree(positions, masses, acceleration, 1.0, 0.001, 0.5);
```

## Simulation Runner

Use `record(duration, recorder)` for a simulation duration or `record_steps(count, recorder)` for an accepted-step count. Both return an independent, chunked trajectory. Ordinary `solve` calls allocate no recording buffers.

```cpp
#include "simulation/simulation.h"
#include "ode/ode.h"

/* Inside a function with a populated double-precision batch and system options. */
auto system = nbody::make_system(bodies, options);
nbody::simulation sim(system, ode::adaptive<double>::gr15(0.01));
nbody::recorder<double> recorder({.save_every = 10, .velocities = true});

auto history = sim.record_steps(100, recorder);
sim.record_steps(50, recorder, history);
const auto last = history.frame(history.frame_count() - 1);
```

This saves 16 frames, including the initial state. The second call continues the first recording.

For a uniform time grid, set `save_interval` in simulation time units. Intermediate samples use cubic Hermite interpolation. Setting `final = false` leaves off-grid endpoints out of the history.

```cpp
nbody::recorder<double> uniform({.save_interval = 0.25, .final = false});
auto samples = sim.record(10.0, uniform);
const auto& run = samples.metadata().value();
auto evaluations = run.counts.evaluations;
```

For irregular samples, pass absolute times as the second recorder argument. This example starts at time zero and saves only the requested frames.

```cpp
nbody::recorder<double> requested({.initial = false, .final = false}, {0.1, 0.35, 1.0});
auto observations = sim.record(1.0, requested);
```

See [recording options and storage](doc/architecture.md#recording-trajectories) for interpolation limits, run metadata, particle selection and custom destinations.

### Solver diagnostics

Set `diagnostics_every` to collect all three quantities every N accepted steps.
Zero (the default) disables collection. The diagnostic clock is independent of
trajectory frames, including interpolated samples.

```cpp
auto history = sim.record(years(1), {
    .save_interval = days(5),
    .diagnostics_every = 10
});
const auto& diagnostics = history.diagnostics();
```

Use `diagnostics` to select columns. This example keeps only the timestep history.

```cpp
auto history = sim.record_steps(500, {
    .diagnostics = {
        .save_every = 1,
        .evaluations = false,
        .rejections = false
    }
});
```

Set only one positive diagnostic interval. Each selected vector has one entry
per `diagnostics.times` timestamp. Unselected vectors stay empty.

- `timesteps` stores the actual step ending at that time, including endpoint
  shortening. `sim.solver().get_last_dt()` returns this value, or zero after reset.
  `get_dt()` gives the configured fixed step or next adaptive proposal.
- `evaluations` and `rejections` are cumulative counts since recording started.
  They include retries and exclude work between recorded segments.

The first diagnostic sample comes after N accepted steps. Initial and final
trajectory frames add no extra samples. A shared recorder continues the count
across segments. Use `history.diagnostic_settings()` to inspect the resolved interval
and selected columns. Both direct HDF5 recording and trajectory export save these
diagnostics. For manual trajectories, the first successful `append_diagnostic()` sets
the interval and column selection for subsequent samples.

## Writing HDF5 trajectories

Link your application to `astro_hdf5` and include `io/hdf5_writer.h`. A writer owns one output file. Reuse the same recorder and writer to continue a run.

```cpp
nbody::recorder<double> recorder({
    .save_interval = 0.1, .velocities = true, .diagnostics_every = 10
});
io::hdf5_writer<double> writer("run.h5", {.compression = 4});
sim.record(10.0, recorder, writer);
sim.record(5.0, recorder, writer);
writer.close();
```

The writer resolves a relative path such as `run.h5` from the application's working
directory. Use an absolute path to choose a specific existing directory. Frames and
diagnostics share the file. By default, each recording call flushes the file.
For many short calls, use
`io::hdf5_writer<double> writer("run.h5", {.flush_on_record = false});`.
Full chunks still write automatically. Call `writer.flush()` to publish the partial chunk and
latest statistics together, then `writer.close()` when finished. An interrupted process can
leave unflushed samples missing or statistics out of date. When the recorder catches
a stepping or sampling exception and publishes partial results, the run metadata
marks the recording as `interrupted`.

To export an existing trajectory, use a fresh writer.

```cpp
io::hdf5_writer<double> output("history.h5");
output.write(history);
output.close();
```

The writer refuses to replace an existing file unless you pass `.overwrite = true`. Compression is off by default. Levels 1 through 9 enable lossless deflate. Call `close()` explicitly to catch delayed write errors. See the [file layout](doc/architecture.md#hdf5-output) for dataset names and metadata.

## Reading HDF5 trajectories

Include `io/hdf5_reader.h` and link `astro_hdf5`. Open a completed file to inspect its metadata and particle IDs without loading the trajectory arrays.

```cpp
io::hdf5_reader<double> reader("run.h5");
const auto id = reader.ids().front();
const auto& run = reader.metadata();  /* Optional for manually assembled trajectories. */

if (reader.frame_count() >= 100)
{
    auto frame = reader.frame(99);
    auto position = reader.position(99, id);
    auto track = reader.path(id, 0, 100);
    auto subset = reader.read(0, 100);
}
```

Ranges take a zero-based offset and a frame count. Use `reader.path(id)` for all timestamps and positions of one particle. Check `reader.has_velocities()` before calling `reader.velocity(index, id)`. Frames and paths own their data, so they remain valid after the reader closes.

Use `reader.read()` to load the full trajectory with its run metadata and diagnostics.
Frame range reads omit both. To inspect solver performance without reading coordinates,
use the independent diagnostic sample index.

```cpp
const auto settings = reader.diagnostic_settings();
const auto samples = reader.diagnostics();
if (reader.diagnostic_count() >= 150)
{
    auto subset = reader.diagnostics(100, 50);  // Samples 100 through 149.
}
```

`reader.has_diagnostics()` is true when sampling was enabled, even before the first
sample. Files without diagnostics return empty vectors and a zero sampling interval.
See [reader behavior](doc/architecture.md#hdf5-input) for precision and validation details.

## Physical measurements and conservation

Use [mechanics](math/mechanics.h) and [gravity](math/grav.h) directly for individual quantities.
The overloads accept vector spans, parallel coordinate arrays and borrowed trajectory frame views.

```cpp
const auto masses = sim.system().particles().masses();
const auto& config = sim.system().config();
const auto& state = sim.state();
auto momentum = math::mech::linear_momentum(masses, state.vel);
auto kinetic = math::mech::kinetic_energy(masses, state.vel);
auto potential = math::grav::gravitational_potential_energy(
    masses, state.pos, config.softening, config.G);
auto energy = math::mech::total_energy(kinetic, potential);
```

Include [analysis/measurements.h](analysis/measurements.h) to request a single quantity.
Each call evaluates only the requested quantity and its dependencies.

```cpp
nbody::recorder<double> recorder({.velocities = true});
auto history = sim.record_steps(100, recorder);

auto current = analysis::linear_momentum(sim);
auto first = analysis::linear_momentum(history, 0);
auto momentum_series = analysis::linear_momentum(history);
auto energy_series = analysis::total_energy(history);
```

The trajectory overload returns an owning [TimeSeries](analysis/time_series.h).
`times[i]` is the recorded timestamp for `values[i]`, including irregular sampling.
The series remains usable after the trajectory is destroyed. An empty trajectory yields
two empty arrays. Nonempty trajectories require run metadata and all particles in the
recorded order.

| Quantity | Value | Requires velocities | Cost per frame |
|---|---|---|---|
| `kinetic_energy` | Scalar | Yes | O(N) |
| `potential_energy` | Scalar | No | O(N²) |
| `total_energy` | Scalar | Yes | O(N²) |
| `linear_momentum` | Vec3 | Yes | O(N) |
| `angular_momentum` | Vec3 | Yes | O(N) |
| `center_of_mass` | Vec3 | No | O(N) |
| `center_of_mass_velocity` | Vec3 | Yes | O(N) |

Include [analysis/conservation.h](analysis/conservation.h) for complete diagnostics.
Use `measure()` when several quantities are needed together for one state.

```cpp
auto initial = analysis::measure(sim);
sim.solve_steps(100);
auto drift = analysis::conservation(initial, analysis::measure(sim));
auto series = analysis::conservation(history);
auto snapshot = analysis::measure(history, 0);
```

For full conservation diagnostics, use a recording with velocities, particle metadata and positive total
mass. A full HDF5 `reader.read()` preserves this metadata. The first saved frame supplies the
reference time. Each result includes absolute energy error, optional relative energy error,
linear and angular momentum drift, and center-of-mass drift from uniform motion.
A zero reference energy leaves `relative_energy_error` empty.

Potential energy sums every massive pair once with the configured softening. A complete
measurement costs O(N²) per frame even when Barnes–Hut advanced the simulation. Use the
individual O(N) mechanics functions when you only need momentum or the center of mass.

## Orbital measurements

Pass the reference ID first and the target ID second. The existing `record()`
particle selection can save just that pair while every body still affects gravity.

```cpp
particle_batch bodies(units::astronomical, presets::bodies::sun);
const auto ids = bodies.add(presets::earth_system(), presets::orbits::earth);
const auto earth = ids[0], moon = ids[1];
auto sim = make_simulation<adaptive::gr15>(make_system(bodies), hours(1));
auto history = sim.record(days(30), {
    .save_interval = hours(6),
    .particles = {earth, moon},
    .velocities = true
});

auto current = analysis::eccentricity(sim, earth, moon);
auto initial = analysis::eccentricity(history, 0, earth, moon);
auto series = analysis::eccentricity(history, earth, moon);
auto elements = analysis::orbital_elements(history, earth, moon);
```

All [orbital measurements](analysis/orbital.h) support those three overloads.
The trajectory overload returns a time series in recorded order. Relative
vectors use target minus reference. Positive radial velocity means increasing
separation. Angles are in radians and other values use the simulation units.

| Required data | Measurements |
|---|---|
| Positions | `relative_position`, `distance` |
| Velocities | `relative_velocity`, `relative_speed` |
| Positions and velocities | `radial_velocity`, `specific_angular_momentum` (vector), `inclination`, `longitude_of_ascending_node` |
| Positions, velocities, masses and G | `specific_orbital_energy`, `eccentricity`, `semi_major_axis`, `orbital_period`, `argument_of_periapsis`, `true_anomaly`, `orbital_elements` |

The two-body elements describe the instantaneous relative state using
μ = G(m₁ + m₂). Perturbations can change them over time. The calculation uses
an unsoftened Newtonian potential even when the simulation uses softening.
Unbound samples have an empty optional period. A parabolic orbit has infinite
semi-major axis. A zero angular momentum vector leaves the orbital plane
undefined, so plane angles and full element recovery throw.

## Scientific Visualization

The plotting system will support 2D and 3D line and scatter plots with multiple labeled data series, logarithmic and linear axes, configurable markers, line styles, and camera orientation.

Planned plots include the following quantities.

### Conservation and Dynamics

- Total energy and relative energy error
- Linear and angular momentum
- Center-of-mass drift
- Particle trajectories and radial distances

### Orbital Analysis

- Eccentricity
- Orbital period
- Semi-major axis

### Numerical Analysis

- Integrator runtime and accuracy
- Numerical convergence
- Adaptive timestep history

The primary plotting library will be [ImPlot3D](https://github.com/brenocq/implot3d/), with [Matplot++](https://alandefreitas.github.io/matplotplusplus/) as an optional plotting backend.

## Astronomical Data

The project will support astronomical initial conditions obtained from [NASA JPL Horizons](https://ssd.jpl.nasa.gov/horizons/).

Future work includes initial epoch management and ephemeris import.

## Rendering and Platform Support

Planned rendering and platform technologies include:

- SDL3 for native desktop applications
- WebGL for browser-based rendering
- WebAssembly through Emscripten for web deployment

## Generate API Documentation

With Doxygen and Graphviz installed, run these commands from the project root on macOS.

```sh
doxygen Doxyfile
open build/docs/html/index.html
```

## Development Roadmap

- [x] Complete the core mathematical and numerical foundations
- [x] Develop ODE solvers and numerical integrators
- [x] Manage particle batches and advance simulations with direct Newtonian gravity
- [x] Record trajectories by accepted step or simulation time with run metadata
- [x] Stream, export and read trajectories with optional HighFive/HDF5 support
- [x] Implement Barnes–Hut gravity and compare it with direct summation
- [x] Measure system-wide energy, momentum and center-of-mass drift
- [ ] Benchmark integrators
- [ ] Develop the 2D and 3D plotting system
- [ ] Integrate astronomical data and reference frames
- [ ] Implement native and web rendering support
