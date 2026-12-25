# Astro Plot

## Overview

Astro Plot is a computational astrophysics application designed for studying gravitational N-body systems, conducting numerical experiments, and visualizing simulation results through 2D and 3D plots.

The project aims to provide a flexible research environment where users can define initial conditions, select numerical integration methods, record physical quantities, and generate plots suited to their research questions. Potential applications include orbital dynamics, gravitational interactions, conservation studies, and numerical accuracy and performance comparisons.

## Current Development

The project is currently in its mathematical foundation stage. The core calculations are organized into independent modules that will support particle dynamics, numerical integration, and scientific visualization.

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

The planned system architecture will manage particle positions, velocities, masses, radii, identities, and names.

The system will provide:

- Particle creation and removal
- Direct Newtonian gravitational interactions
- Configurable gravitational softening
- Simulation stepping and time management
- Position snapshots and physical measurements
- State access for analysis and plotting

### Future gravity solver — Barnes–Hut

Direct summation is the first priority for orbital simulations. For larger systems, we plan to add an optional Barnes–Hut octree that approximates the gravity of distant particle groups. We will compare its acceleration errors and runtime against direct summation across a range of opening angles. [barnes_hut.h](system/barnes_hut.h) and [barnes_hut.tpp](system/barnes_hut.tpp) are placeholders.

## Simulation Runner

The simulation runner will provide a configurable workflow for conducting numerical experiments.

Users will be able to define initial conditions, simulation duration, integration parameters, recording intervals, and custom measurements.

The runner will also support comparisons across multiple integrators, benchmark repetitions, runtime measurements, and accepted and rejected timestep counts.

Simulation results will be organized into reusable structures containing position histories, orbital elements, physical measurements, integration settings, and benchmark results.

## Scientific Visualization

The plotting system will support 2D and 3D line and scatter plots with multiple labeled data series, logarithmic and linear axes, configurable markers, line styles, and camera orientation.

Planned measurements include:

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
- [ ] Implement particle batch, system management and gravitational stepping
- [ ] Implement simulation recording and benchmarking
- [ ] Develop the 2D and 3D plotting system
- [ ] Integrate astronomical data and reference frames
- [ ] Implement native and web rendering support
