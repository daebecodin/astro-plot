# Astro Plot

## Overview

Astro Plot is a computational astrophysics application designed for studying gravitational N-body systems, conducting numerical experiments, and visualizing simulation results through 2D and 3D plots.

The project aims to provide a flexible research environment where users can define initial conditions, select numerical integration methods, record physical quantities, and generate plots suited to their research questions. Potential applications include orbital dynamics, gravitational interactions, conservation studies, and numerical accuracy and performance comparisons.

## Building and testing

The header-only `astro_plot` target requires C++20. Conan 2 can supply GoogleTest and optional HDF5 dependencies. The [recipe](conanfile.py) adapts the [Engine3D Conan starter](https://github.com/engine3d-dev/conan-starter) for a library. Use a Conan profile with C++20 or newer and a local CMake installation.

Standalone builds compile the header checks and tests in strict C++20 mode. Applications linking `astro_plot` can use newer standards. The command below also selects C++20 for Conan host dependencies without changing your global profile. The generated presets require CMake 3.23 or newer.

```sh
conan build . --build=missing -s:h compiler.cppstd=20
ctest --preset conan-release --output-on-failure
```

To enable the optional `astro_plot_hdf5` target and its file round-trip test, run

```sh
conan build . --build=missing -s:h compiler.cppstd=20 -o '&:with_hdf5=True'
ctest --preset conan-release --output-on-failure
```

Conan supplies HighFive 3.1.1, HDF5 1.14.6 and zlib. Add `-o '&:with_tests=False'` to omit GoogleTest. The optional target supplies the [writer](io/hdf5_writer.h) and [reader](io/hdf5_reader.h). For `io/` and `tests/io/`, clangd uses the Conan Release compilation database in `build/Release`.

**Concurrent simulations.** HighFive has [thread-safety limitations](https://highfive-devs.github.io/highfive/) even with a thread-safe HDF5 library. Keep all file operations on one thread per process. See [concurrent output](doc/architecture.md#concurrent-output) for the proposed design.

With system packages, use CMake directly. Both `BUILD_TESTING` and `ASTRO_PLOT_HDF5` default to off in standalone CMake builds. Enabling HDF5 requires a discoverable HighFive 3 CMake package and its HDF5 dependencies.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Current Development

Astro Plot is a C++20 library for running and recording N-body simulations without a renderer. It supports fixed and adaptive integration, direct and Barnes–Hut gravity, in-memory trajectories and optional HDF5 storage. Conservation diagnostics work on live simulations and saved trajectories. Plotting is planned.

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
ode::Fixed<double>::RK4 fixed(0.01);
ode::Embedded<double>::RKF78 solver(0.01);  /* Same type as ode::OdeRKF78<double>. */

solver.initialize(0.0, system.initial_state());
solver.set_tolerances(1e-11, 1e-11);
solver.solve(system, 10.0);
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

`OdeGR15` defaults to PRS23, the per-body controller used by [REBOUND's IAS15](https://rebound.hanno-rein.de/integrators/ias15/). Choose it for systems with different orbital timescales. Choose `Global` to compare against earlier Astro Plot runs using the highest acceleration coefficient.

```cpp
using GR15 = ode::OdeGR15<double>;
GR15 solver(0.01);                           /* PRS23 */
GR15 baseline(0.01, GR15::Controller::Global);
```

Both modes reuse the previous prediction error to improve the next initial guess. See [GR15 usage and settings](doc/architecture.md#gaussradau-15) for tolerance units, retry rules and comparison guidance.

## Particle and System Management

Build the initial conditions with `particle::ParticleBatch`. Each particle has a stable ID, name, mass, radius, position and velocity. Removing a particle preserves the IDs of the remaining particles. A zero mass represents a tracer.

Use `nbody::make_system(bodies, config)` to validate the batch and transfer ownership to a shared system. The system evaluates gravity at the positions supplied by each solver stage. [Direct summation](system/direct_gravity.tpp) is the default. Configure the gravitational constant and softening length through `SystemConfig`. Each simulation owns its solver and tracks its own time.

### Barnes–Hut gravity

For larger particle batches, select [Barnes–Hut](system/barnes_hut.h) when building the system.

```cpp
auto system = nbody::make_system(bodies, {
    .G = 1.0,
    .softening = 0.001,
    .gravity = nbody::GravitySolver::BarnesHut,
    .opening_angle = 0.5
});
nbody::Simulation sim(system, ode::OdeRK4<double>(0.01));
sim.solve_steps(100);
```

The default opening angle is 0.5. Smaller values open more cells. Zero disables grouping and
evaluates every massive source individually. Summation order can still differ from direct gravity.
Check force errors against direct summation for your particle distribution. The opening angle
controls spatial approximation independently of the integrator's timestep and tolerances.

For standalone force evaluations, keep a tree object to reuse its buffers. Supply a separate
acceleration field with one entry per particle.

```cpp
nbody::BarnesHut<double> tree;
tree(positions, masses, acceleration, 1.0, 0.001, 0.5);
```

## Simulation Runner

Use `record(duration, recorder)` for a simulation duration or `record_steps(count, recorder)` for an accepted-step count. Both return an independent, chunked trajectory. Ordinary `solve` calls allocate no recording buffers.

```cpp
#include "simulation/simulation.h"
#include "ode/ode.h"

/* Inside a function with a populated double-precision batch and configuration. */
auto system = nbody::make_system(bodies, config);
nbody::Simulation sim(system, ode::Adaptive<double>::GR15(0.01));
nbody::Recorder<double> recorder({.save_every = 10, .velocities = true});

auto history = sim.record_steps(100, recorder);
sim.record_steps(50, recorder, history);
const auto last = history.frame(history.frame_count() - 1);
```

This saves 16 frames, including the initial state. The second call continues the first recording.

For a uniform time grid, set `save_interval` in simulation time units. Intermediate samples use cubic Hermite interpolation. Setting `final = false` leaves off-grid endpoints out of the history.

```cpp
nbody::Recorder<double> uniform({.save_interval = 0.25, .final = false});
auto samples = sim.record(10.0, uniform);
const auto& run = samples.metadata().value();
auto evaluations = run.counts.evaluations;
```

For irregular samples, pass absolute times as the second recorder argument. This example starts at time zero and saves only the requested frames.

```cpp
nbody::Recorder<double> requested({.initial = false, .final = false}, {0.1, 0.35, 1.0});
auto observations = sim.record(1.0, requested);
```

See [recording options and storage](doc/architecture.md#recording-trajectories) for interpolation limits, run metadata, particle selection and custom destinations.

## Writing HDF5 trajectories

Link your application to `astro_plot_hdf5` and include `io/hdf5_writer.h`. A writer owns one output file. Reuse the same recorder and writer to continue a run.

```cpp
nbody::Recorder<double> recorder({.save_interval = 0.1, .velocities = true});
io::HDF5Writer<double> writer("run.h5", {.compression = 4});
sim.record(10.0, recorder, writer);
sim.record(5.0, recorder, writer);
writer.close();
```

By default, each recording call flushes the file. For many short calls, use
`io::HDF5Writer<double> writer("run.h5", {.flush_on_record = false});`.
Full chunks still write automatically. Call `writer.flush()` to publish the partial chunk and
latest statistics together, then `writer.close()` when finished. An interrupted process can
leave unflushed samples missing or statistics out of date.

To export an existing trajectory, use a fresh writer.

```cpp
io::HDF5Writer<double> output("history.h5");
output.write(history);
output.close();
```

The writer refuses to replace an existing file unless you pass `.overwrite = true`. Compression is off by default. Levels 1 through 9 enable lossless deflate. Call `close()` explicitly to catch delayed write errors. See the [file layout](doc/architecture.md#hdf5-output) for dataset names and metadata.

## Reading HDF5 trajectories

Include `io/hdf5_reader.h` and link `astro_plot_hdf5`. Open a completed file to inspect its metadata and particle IDs without loading the trajectory arrays.

```cpp
io::HDF5Reader<double> reader("run.h5");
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

Use `reader.read()` to load the full trajectory with its run metadata. Range reads omit full-run statistics. See [reader behavior](doc/architecture.md#hdf5-input) for precision and validation details.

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

Include [analysis/conservation.h](analysis/conservation.h) to compare two snapshots or
produce a time series. The measurement functions leave the solver state unchanged.

```cpp
auto initial = analysis::measure(sim);
nbody::Recorder<double> recorder({.velocities = true});
auto history = sim.record_steps(100, recorder);

auto drift = analysis::conservation(initial, analysis::measure(sim));
auto series = analysis::conservation(history);
auto first = analysis::measure(history, 0);
```

For saved data, use a complete recording with velocities, particle metadata and positive total
mass. A full HDF5 `reader.read()` preserves this metadata. The first saved frame supplies the
reference time. Each result includes absolute energy error, optional relative energy error,
linear and angular momentum drift, and center-of-mass drift from uniform motion.
A zero reference energy leaves `relative_energy_error` empty.

Potential energy sums every massive pair once with the configured softening. A complete
measurement costs O(N²) per frame even when Barnes–Hut advanced the simulation. Use the
individual O(N) mechanics functions when you only need momentum or the center of mass.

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

This will include SI and astronomical units, unit conversions, gravitational constants, barycentric and heliocentric reference frames, and initial epoch management.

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
