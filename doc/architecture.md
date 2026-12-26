# N-body solver architecture

These decisions can evolve. Ask the project owner for approval before changing them.

## Simulation ownership

Two simulations can share one physical system while advancing independently.

```mermaid
flowchart TD
    A["Simulation A"] -->|shared ownership| S["System<br/>Masses, initial conditions, force model"]
    B["Simulation B"] -->|shared ownership| S
    A -->|owns by value| E["OdeEuler"]
    B -->|owns by value| R["OdeRK4"]
    E -->|owns| X["State A, time, counters"]
    R -->|owns| Y["State B, time, counters"]
```

Examples assume `using namespace astro;` for the public API. Each simulation holds a `std::shared_ptr<const system<real>>` and selects its integrator at compile time. The system stays alive until the last shared owner releases it. Keep any mutable aliases read-only during runs.

Each integrator starts with a copy of the initial state. The [simulation](../simulation/simulation.h) passes the system to the integrator for derivative evaluations. It requires no plotting backend and stores no trajectory history.

```cpp
#include "ode/ode.h"
#include "simulation/simulation.h"

/* Inside a function with a populated double-precision batch and system options. */
auto system = nbody::make_system(bodies, options);
nbody::simulation rk_run(system, ode::fixed<double>::rk4(0.01));
nbody::simulation radau_run(system, ode::adaptive<double>::gr15(0.01));
rk_run.solve(10.0, ode::endpoint_policy::exact);
radau_run.solve(10.0);
const auto& live = radau_run.state();
```

`make_system` consumes the batch on success. Configure each solver before construction. The optional third argument to `simulation` sets the starting time, which defaults to zero. Use `step()`, `step(dt)`, or `solve_steps(count)` for step-based control. Read statistics through `solver()`. The live state changes as the simulation advances. Copy it to keep a snapshot.

`reset()` restores the initial state, time and starting timestep, clears integration counters and preserves solver settings. The `ode::adaptive` group includes all four `ode::embedded` pairs and GR15.

## Physical units and gravity settings

`particle_batch` carries the selected `unit_system`. Select `units::normalized(G)` for numerical
experiments or choose physical descriptors such as `units::au`, `units::solar_mass` and
`units::day`. Custom descriptor symbols must have static storage. A default batch uses SI
gravity and leaves recording labels unspecified for compatibility.

`make_system` resolves `system_options` into an immutable `system_config` before taking
particle ownership. Only the resolved configuration stores numerical G. The simulation
factory converts the initial step once. Duration overloads convert at entry, and the
recorder resolves scheduled times when a session starts. Neither the force loop nor the
interpolator performs unit conversions.

## Orbital initialization

`bodies.add(properties, orbit)` uses the default primary. The overload
`bodies.add(primary, properties, orbit)` selects a primary for that insertion only.
Both resolve a numerical or tagged semi-major axis through `astro::resolve<real>`.
For example, in SI units, `2000.0` and `kilometers(2)` give the same axis.

For bound orbits, supply `.orbital_period = days(365.25)` or a positive number
in batch time units. Normalized batches require a number. Single bodies, binaries,
collections and subsystems share the same conversion. Astro derives
a = ∛(μ(T / 2π)²) once during initialization. For a subsystem, μ includes its
total mass and the outer primary's mass.

With a period present, zero (the default axis) means derive the axis. A nonzero
axis must agree with the period within floating-point rounding tolerance. This
allows reusing bound elements from `cartesian_to_keplerian` with the same μ.
For hyperbolic orbits, supply a negative semi-major axis and omit the period.

In `astro::math::grav`, `gravitational_parameter(m, G)` returns Gm for one source.
The two-body overload `gravitational_parameter(M, m, G)` requires the third argument
and returns G(M + m). A massless tracer therefore uses GM. The particle helper
`detail::relative_state` computes Cartesian position and velocity relative to the primary.
The batch adds the primary's position and velocity before storing the particle.

### Binary and collection initialization

```cpp
particle_batch bodies(units::astronomical);
auto [a, b] = bodies.add_binary(
    {.name = "A", .mass = solar_masses(1)},
    {.name = "B", .mass = solar_masses(1)},
    {.semi_major_axis = au(1)});
```

The elements describe B relative to A. Each star in this circular example starts
0.5 AU from the origin. For either relative position or velocity q, the two values are
−m₂q/(m₁ + m₂) and m₁q/(m₁ + m₂). Only the new pair is centered. Existing particles
and the default primary stay unchanged.

| Call | Input |
|---|---|
| `add(states)` | Cartesian bodies in the batch frame |
| `add(group)` | Each `orbital_body` contains a body and orbit about the default primary |
| `add(primary, group)` | The same grouped inputs about a specified particle ID |
| `add(primary, properties, orbits)` | Equal-length arrays of body properties and orbital elements |

Collections accept arrays, vectors or spans and return IDs in input order. If an insertion
fails, the batch restores its particles and next ID. Reacquire borrowed views after an
insertion attempt because storage may have moved.

### Orbital subsystems

The outer orbit describes the subsystem's barycenter relative to the selected primary.
This example uses idealized circular orbits.

```cpp
particle_batch earth_system(units::astronomical, {"Earth", earth_masses(1)});
earth_system.add({"Moon", earth_masses(0.0123)}, {.semi_major_axis = kilometers(384400)});

particle_batch solar_system(units::astronomical, {"Sun", solar_masses(1)});
auto ids = solar_system.add(earth_system, {.semi_major_axis = au(1)});
```

Use `add(primary, subsystem, orbit)` to choose another destination primary by ID.
Both batches must use the same units. The source needs positive total mass and can
include tracers. It needs no default primary.

Astro subtracts the source center of mass and bulk velocity, then places the group
using μ = G(M_primary + M_subsystem). The source stays reusable. The returned IDs
belong to the destination in source storage order. Every member participates in
the same gravity calculation as the other particles. No hierarchy persists.

## Gravity evaluation

The default `gravity_solver::direct` updates both particles in each unordered pair.
`gravity_solver::barnes_hut` evaluates each target independently. The approximation can
produce a net force on an isolated system, so check momentum drift for long integrations.

Each simulation owns a reusable [tree](../system/barnes_hut.h). Every force evaluation rebuilds
it from the current stage, including trial stages that the integrator may reject. Standalone
callers can reuse a tree or call `nbody::barnes_hut_acceleration` for a single evaluation.
Use separate workspaces for concurrent evaluations.

The tree partitions positive-mass particle indices into eight octants. A scratch buffer
keeps the original particle order intact. Zero-mass tracers receive accelerations and
contribute no mass. Subdivision stops at eight sources, depth 64 or a vanishing child width.
The depth limit can leave larger groups in a leaf. Leaves sum individual sources and skip
self-interactions. Coincident massive sources require positive softening.

An internal cell of width $s$ at distance $d$ from its center of mass to the target is
approximated by a single point mass when $s/d < \theta$ and the target lies outside the cell.
The opening test uses geometric distance. Direct interactions and accepted cells use the
same softened force law. See [octree geometry](../math/octree.h) and
[mass aggregation](../math/barnes_hut.h).


## Solver callbacks

The recorder uses `solver.solve(system, duration, accepted)` and `solver.solve_steps(system, count, accepted)`. Both call `accepted()` after the solver commits each step. Rejected attempts and zero-step runs produce no calls. Fixed solvers also accept a fourth argument for the endpoint policy, as in `solver.solve(system, duration, accepted, ode::endpoint_policy::exact)`.

## Recording trajectories

[Recorder](../simulation/recorder.h) samples the solution after each accepted step. [Trajectory](../simulation/trajectory.h) owns the saved frames independently of the simulation. Each [chunk](../simulation/chunk.h) holds consecutive frames in separate coordinate arrays. A frame borrows read-only spans. Keep the trajectory alive while using a frame or path.

| `record_options` field | Default | Behavior |
|---|---|---|
| `save_every` | `1` | Positive count of accepted steps per sample |
| `save_interval` | Unset | Positive finite time between samples. Leave `save_every` at 1 |
| `save_times` | Empty | Strictly increasing absolute times. Use only one cadence |
| `units` | Empty | Explicit physical units supply labels automatically. Labels alone never rescale values |
| `particles` | Empty | All particles in system order, or selected IDs in the specified order |
| `velocities` | `false` | Include velocities alongside positions |
| `initial` | `true` | Save the starting state once per recording |
| `final` | `true` | Save each call's endpoint if its timestamp has not already been saved |

```cpp
const auto ids = sim.system().particles().ids();
nbody::recorder<double> selected({
    .save_every = 3,
    .particles = {ids.back(), ids.front()},  /* Requires at least two bodies. */
    .velocities = true
});

auto history = sim.record_steps(2, selected);
sim.record_steps(4, selected, history);
auto orbit = history.path(ids.front());
```

The example records steps 0, 2, 3 and 6. Saving the first endpoint at step 2 leaves the next scheduled sample at step 3. Rejected attempts never count. Adaptive intervals can vary in physical time. Step-based frames store the actual solver time. Fixed-duration recording follows the fixed solver's default nearest-step policy, which can take zero steps.

### Physical-time sampling

Use the same `save_interval` and start time for comparisons across adaptive solvers. Set `final = false` for a uniform grid. With the default `final = true`, an off-grid endpoint adds a sample at the actual end of each call. Sampling leaves solver steps and force evaluations unchanged.

```cpp
nbody::recorder<double> uniform({
    .save_interval = 0.25,
    .velocities = true,
    .final = false,
    .units = {.length = "km", .mass = "kg", .time = "s"}
});
auto data = sim.record(10.0, uniform);
const auto& run = data.metadata().value();
const auto& settings = *run.settings;
```

The [time sampler](../simulation/time_sampler.h) computes targets from the first time plus an integer multiple of the interval. Consecutive calls with the same destination share that grid. Advancing without recording starts a new grid on resumption. Skipped intervals produce no samples.

At a step boundary the sampler stores the accepted solution and merges roundoff-sized timestamp differences. Inside a step it uses a cubic Hermite polynomial matching position and velocity at both ends. Its derivative supplies the sampled velocity. Even position-only recording needs endpoint velocities for interpolation. The sampler retains the previous selected state and reuses a temporary output buffer.

**Accuracy limit.** Interpolated points can be less accurate than the accepted states of high-order solvers. A smaller output interval gives more samples of the same polynomial. For close encounters, reduce the integration step or adaptive maximum timestep and check convergence. Use step-based recording to inspect the solver's actual accepted states.

### Explicit recording times

Pass a nonempty, strictly increasing list of finite absolute times to the recorder overload. Leave `save_every` at 1 and `save_interval` unset.

```cpp
nbody::recorder<double> requested({.initial = false, .final = false}, {0.1, 0.35, 1.0});
auto history = sim.record(0.5, requested);
sim.record(0.5, requested, history);
```

Starting at zero, the first call saves 0.1 and 0.35. The second saves 1.0. The same interpolation applies between accepted steps. Explicit times use exact comparisons so adjacent targets stay distinct. Resuming after a gap skips missed targets. The default boundary flags add the initial state and each call's endpoint unless already saved. Disabling them still keeps explicitly requested boundaries.

`history.metadata()->settings->save_times` holds the full requested list. Read frame times for the samples actually stored.

### Run metadata

[RunMetadata](../simulation/metadata.h) stores the first and last recording times, successful samples and counts of accepted steps, rejected attempts and force evaluations. Counters exclude work before recording and between recording calls. The time bounds include the endpoints even when neither endpoint is saved.

The recorder and trajectory share immutable settings. These include the method, initial timestep proposal, adaptive tolerances and limits when applicable, GR15 controller, gravity configuration, sampling options, unit labels, total particle count and recorded particle properties in column order. Labels are supplied by the caller. Metadata describes a run and does not contain restartable solver state or the initial conditions of omitted bodies.

After recording, use `history.metadata()` or `recorder.metadata()`. A manually populated trajectory can have no metadata. Resetting the recorder leaves existing history intact.

### Recording lifetime

- The two-argument overloads start a fresh recording at the current simulation time. They reset the recorder's cadence and sample count.
- The three-argument overloads append to caller-owned storage. Continue with the same recorder and destination. Only steps taken during recording count toward the cadence.
- Each simulation run has an internal identity. Copying or resetting a simulation starts an independent run, even when the system, solver and time match. Moving a simulation preserves its recording session.
- To switch runs, call `recorder.reset()` and supply a fresh destination, or use the two-argument overload to start a new trajectory.
- `sample_count()` counts successful writes. An output exception propagates after any already accepted step. The simulation stays at that accepted state.

### Custom storage

A destination satisfies `recording_storage<Storage, real>` by providing `void append(real time, const ode::state<real>& state)`. Consume or copy the borrowed data before returning. Read velocities only when requested. A destination can provide `initialize(ids, velocities)` to receive the ordered particle IDs and velocity flag before the first frame, even for a zero-step call. Copy the IDs if the destination retains them. Continuing the same recording skips initialization. Before advancing the solver, the recorder checks `is_open()`, `ids()` and `has_velocities()` when the destination exposes them. A closed, failed or moved-from HDF5 writer reports `false` from `is_open()` even when no sample is due. Destinations may implement `set_metadata(const run_metadata<real>&)` to receive a summary after each successful call.

If stepping or final sampling throws, the simulation also attempts to publish the counts and samples collected up to that point. It skips any further sampling and rethrows the original exception. For deferred HDF5 output, call `flush()` or `close()` after catching the exception to publish the partial recording. When the recorder publishes this partial summary, it marks the recording as interrupted.
The optional `/statistics` attribute `interrupted` stays true across later segments.
Older files without this attribute default to false. An abrupt process exit may prevent
the summary from being written, so a false value cannot establish that a run finished.

The all-particle path forwards the live state. For selected particles the recorder resolves IDs once and reuses a buffer. Standalone callers can use `initialize(system)`, `initial(...)`, `sample(...)` after each accepted step and `final(...)` at the endpoint. The optional `astro_hdf5` target links HighFive and its HDF5 backend.

### HDF5 output

[HDF5Writer](../io/hdf5_writer.h) creates one file per recording. It accepts the same ordered selection and optional velocities as `trajectory`. Both use [Chunk::capacity](../simulation/chunk.h) to target 8 MiB per buffer, capped at 4,096 frames. A larger single frame occupies its own buffer. The writer copies borrowed coordinates before returning from `append()` and reuses the buffer after writing each batch. When exporting an existing trajectory, `write(history)` writes its chunks directly without allocating a second frame buffer. Storage backends use the internal `nbody::detail::trajectory_access` helper to borrow or transfer chunks. Application code uses the frame, path and sample APIs.

The reader and writer share [schema paths and dataset handles](../io/hdf5_schema.h). The root attribute `schema_version` is 1. Dataset dimensions below use F for saved frames and N for selected particles. Times and coordinates retain the simulation scalar type.

| Path | Contents |
|---|---|
| `/particles/id` | N unsigned 64-bit IDs in column order |
| `/trajectory/time` | F strictly increasing simulation times |
| `/trajectory/position/{x,y,z}` | Three F × N coordinate arrays |
| `/trajectory/velocity/{x,y,z}` | Three F × N arrays when velocities are enabled |
| `/diagnostics` | Optional group with accepted-step interval attribute `save_every` |
| `/diagnostics/time` | D accepted-step endpoints, independent of frame count F |
| `/diagnostics/timestep` | D accepted step sizes when selected |
| `/diagnostics/{evaluations,rejections}` | D cumulative unsigned 64-bit counts per selected column |
| `/particles/{name,mass,radius}` | Selected particle properties in column order |
| `/solver`, `/gravity`, `/units` | Attributes for the method, initial timestep, adaptive settings, gravity and labels |
| `/recording` | Sampling attributes and optional `save_times` dataset |
| `/statistics` | Start and end times, samples, accepted steps, rejections and evaluations |

The `/gravity` attributes `solver` and `opening_angle` record the force method and its
configured angle. Legacy schema 1 recordings without either attribute use direct gravity.
A file containing only one of the two attributes is incomplete.

Diagnostic samples use an independent buffer of 4,096 rows. A run shorter than its
diagnostic interval still creates the selected columns with zero rows. Export writes
existing diagnostic vectors directly. A manual trajectory retains its first successful
diagnostic append's interval and column selection for export. Subsequent appends
must use the same settings. Clearing a streaming buffer retains its allocated capacity.

With run statistics, the expected row count is `accepted / save_every` using integer
division. An interrupted recording can contain fewer rows if sampling failed after
an accepted step. Extra rows are always invalid. Manual files without statistics
skip this comparison. Counters may stay constant but cannot decrease across batches.

Manual trajectories without run metadata store only IDs and trajectory datasets. With the default `flush_on_record = true`, completing a recording call writes any partial chunk, stores settings once, updates cumulative statistics and flushes the file. Continuing with the same recorder and open writer extends the datasets. Reopening an existing file for append is unsupported. Enabling overwrite truncates the file at construction.

With `flush_on_record = false`, full chunks still extend the datasets. The writer retains the partial chunk and the latest cumulative run summary until `flush()` or `close()`, even for calls that save no frames. A flush with no pending changes does nothing. A crash can leave dataset lengths ahead of the saved statistics. A flush does not make the file an atomic snapshot or save solver restart state.

Use `flush()` for intermediate manual output and `close()` to report pending write errors. Destruction attempts a final flush but cannot propagate exceptions. After an I/O failure, treat the file as incomplete.

### HDF5 input

[HDF5Reader](../io/hdf5_reader.h) opens a completed file read-only. Construction checks schema version 1, unique particle IDs, dataset dimensions, axis types and metadata consistency. When present, metadata must satisfy the simulation’s gravity, particle, sampling and solver constraints. Run bounds must be finite and ordered. Coordinates and timestamps are loaded on demand. Use a reader matching the file precision or read float data into doubles. Reading doubles into floats is rejected to avoid silently merging distinct timestamps.

`read()` transfers validated chunks into a trajectory without a second coordinate copy. `read(offset, count)` uses the same chunk budget for selected rows. The range overload always omits run metadata and diagnostics, even if the range covers every frame. The original counters remain available through `reader.metadata()`. Empty ranges at the end of the file are valid.

`frame(index)` returns an owning snapshot. `path(id, offset, count)` selects the time range and one position column per axis. The reader resolves stable IDs through the same sorted slot index as the in-memory trajectory. Time ordering is checked over the rows loaded by trajectory and path reads. Use a full read to check the entire time sequence.

A full read transfers diagnostic vectors into the trajectory. `diagnostics(offset, count)`
loads only the requested diagnostic rows and preserves cumulative counts. Validation
checks increasing times, positive finite timesteps and nondecreasing counters within
the selected rows. Use `diagnostics()` to validate the complete sequence without
loading particle coordinates. A missing diagnostic group disables sampling, while
an empty group with the required zero-length datasets preserves its settings.

### Concurrent output

[HighFive documents thread-safety limitations](https://highfive-devs.github.io/highfive/) even when HDF5 itself is built with thread safety. Separate file names prevent overwrites but do not guarantee safe simultaneous calls within a process.

For independent runs today, use one process per simulation with a unique output file. Open files inside the owning process. For several simulation threads in one process, keep all HighFive and HDF5 operations on one I/O thread, including creation, reads, writes, metadata updates, flushing and destruction. Never pass open handles between threads.

If asynchronous output becomes necessary, use this design:

1. Each simulation owns its recorder. Copy borrowed state into owned frame buffers before `append()` returns. Never enqueue spans into live solver or recorder memory.
2. Move completed chunks into a bounded queue tagged by run and sequence number. Block producers when full to bound memory and preserve every sample.
3. The I/O thread owns one file per run and writes chunks in order. Send final metadata after the last chunk, then flush and close. Report failures to the producer and wake blocked threads.
4. Test simultaneous runs with distinct IDs and timestamps. Compare files against serial runs and cover queue saturation, write failures and shutdown.

This is a design constraint for future I/O. The current build integration introduces no worker threads or synchronization.

## Current ODE class layout

**Source snapshot · Phase 2.4**  
Arrows point from public base classes to derived classes. Grouped boxes list sibling classes.

```mermaid
flowchart TD
    B[OdeBase] --> F[OdeFixed]
    B --> A[OdeAdaptive]
    A --> E[OdeEmbedded]
    A --> G[OdeGR15]
    F --> M["OdeEuler · OdeEulerCromer<br/>OdeLeapfrog · OdeRK4<br/>OdeAdamsBashforth · OdeWHFast"]
    E --> N["OdeRKF45 · OdeRKF78<br/>OdeDoPri54 · OdeVern65"]
```

- [OdeBase](../ode/core/ode_base.h) owns the current [State](../ode/core/ode_state.h), time, timestep and counters. `derivative` holds velocities and accelerations.
- `ode_euler`, `ode_euler_cromer` and `ode_leapfrog` privately inherit `ode_rk`. `ode_rk4` and all four embedded methods privately inherit both `ode_rk` and `ode_erk`.
- The base supports initialization and validation. Each method fixes its stage count internally. [OdeRK](../ode/util/ode_rk.h) reuses one derivative buffer per stage and resizes it when the particle count changes. Forward Euler and Euler–Cromer each evaluate the derivatives once per step. Forward Euler advances position with the initial velocity. Euler–Cromer uses the updated velocity.
- [Leapfrog](../ode/fixed/ode_leapfrog.h) uses two acceleration evaluations and one derivative buffer. It applies a half kick, a full drift and a second half kick to a trial state. The solver swaps in that state only after both evaluations succeed. Use this method for accelerations independent of velocity.

## Adaptive integration

[OdeAdaptive](../ode/core/ode_adaptive.h) owns timestep bounds, tolerances and retry limits. The [coefficient headers](../ode/util/coefficients/) contain the immutable method tables. Each solver owns its working storage.

### Gauss–Radau 15

[OdeGR15](../ode/adaptive/ode_gr_15.tpp) solves $r'=v$ and $v'=a(t,r,v)$. Supply the usual system callback. GR15 uses its `dvdt` field and integrates the acceleration polynomial once for velocity and twice for position. Forces may depend on velocity.

```cpp
ode::ode_gr15<double> solver(0.01);
solver.initialize(0.0, system.initial_state());
solver.set_tolerances(1e-14, 1e-9);
solver.solve(system, 10.0);
```

The solver samples the initial acceleration once per attempt. Each correction sweep visits the seven remaining [Radau nodes](../ode/util/coefficients/gr_15.h). A Newton correction changes the polynomial at the current node while preserving its values at earlier nodes. The sweep converges when all acceleration residuals reach the rounding scale of the polynomial evaluation. After 12 unsuccessful sweeps the solver requests half the timestep.

#### Choosing a controller

`ode_gr15` defaults to `controller::prs23`, also the default in [REBOUND's IAS15](https://rebound.hanno-rein.de/integrators/ias15/). To compare controllers on the same initial conditions, use independent solvers and the same physical duration.

```cpp
using gr15 = ode::ode_gr15<double>;
gr15 adaptive(0.01);
gr15 baseline(0.01, gr15::controller::global);

for (auto* run : {&adaptive, &baseline})
{
    run->initialize(0.0, system.initial_state());
    run->set_tolerances(0.0, 1e-9);
    run->solve(system, 10.0);
}
```

Compare energy drift and trajectory error at the same time alongside `get_neval()`, `get_nstep()` and `get_nreject()`. Equal tolerances can give different accuracy. Use `get_controller()` to inspect the selection. Calling `set_controller(gr15::controller::global)` changes the rule for the next proposal and preserves the current timestep, state and history.

**PRS23** is useful when a small subsystem changes rapidly while a different body dominates the acceleration. GR15 differentiates each body's acceleration polynomial at the endpoint to estimate jerk $j$ and snap $s$. The shortest valid timescale sets one shared timestep.

$$
\tau_i = \sqrt{\frac{2\|a_i\|^2}{\|j_i\|^2+\|a_i\|\|s_i\|}},
\qquad
h_{\rm next}=\min_i \tau_i (5040\,\epsilon_i)^{1/7}.
$$

Use zero absolute tolerance for the standard relative rule. Astro also supports an acceleration floor through $\epsilon_i=\mathrm{rtol}+\mathrm{atol}/\|a_i\|$. A positive absolute tolerance loosens the restriction for weak accelerations. Bodies with zero initial or endpoint acceleration or constant acceleration supply no timescale. If none apply, the controller proposes fourfold growth. PRS23 retries a converged step when the proposal is below one quarter of the attempted step. It caps growth at fourfold.

**Global** retains the earlier coefficient criterion. Choose it for comparisons with prior runs or to control the highest polynomial coefficient directly. With normalized time $u$ and $a(u)=a_0+b_0u+\dots+b_6u^7$, the error estimate is

$$
E = \frac{\max |b_6|}{\mathrm{atol} + \mathrm{rtol}\max |a_{\mathrm{end}}|}.
$$

Both maxima cover all bodies and axes. Global accepts $E \le 1$ and proposes a step factor of $0.9 E^{-1/7}$ limited to $[0.25,4]$. A zero seventh coefficient allows fourfold growth. Use positive absolute tolerance if acceleration can vanish.

Both modes default to zero absolute tolerance and relative tolerance `1e-9` for double or `1e-3` for float. Both obey the configured timestep bounds and retry limit. Prefer double for orbital accuracy studies.

#### Prediction error correction

For each trial, GR15 translates the last accepted polynomial using the actual timestep ratio. Let $E_n$ be the translated coefficients before correction and $B_n$ the coefficients after convergence. The next sweep starts from $E_{n+1} + (B_n - E_n)$. This can save force evaluations when extrapolation errors repeat. It can also cost extra sweeps when errors change rapidly. The correction affects only the starting guess.

Rejected attempts and failed callbacks leave the accepted history intact. A reset or timestep increase above fourfold starts with constant acceleration and clears the correction on acceptance. Reset after changing the force law.

**Future work** — Measure long-term energy drift before adding compensated accumulation. Profile correction sweeps before adding stagnation detection.

## Fixed-step integration

[OdeFixed](../ode/core/ode_fixed.h) continues from the current state. Each call preserves the configured timestep and accumulates step and evaluation counts.

**The default can take zero steps.** `solve` uses `fixed_step_nearest`. A duration shorter than half the configured timestep can leave the clock and state unchanged. Ties favor the earlier time. Select `endpoint_policy::exact` when reaching the requested time matters.

With a timestep of 1.0, each example below starts at time zero.

| Call | Final time |
|---|---:|
| `solver.solve(system, 0.4)` | 0.0 |
| `solver.solve(system, 0.4, ode::endpoint_policy::exact)` | 0.4 |
| `solver.solve_steps(system, 3)` | 3.0 |

Only `exact` can shorten the last step. Use `fixed_step_before` to stay at or before the target, or `fixed_step_after` to reach or pass it.

### Classical Runge–Kutta (RK4)

[OdeRK4](../ode/fixed/ode_rk_4.tpp) stores four slopes in `ode_rk<real, 4>`. [OdeERK](../ode/util/ode_erk.h) reuses one trial state. Each trial starts from the same particle positions and velocities $y_n=(\mathbf r_n,\mathbf v_n)$. The callback supplies both derivatives $f=(\dot{\mathbf r},\dot{\mathbf v})$.

$$
\begin{aligned}
k_1 &= f(t_n,y_n) \\
k_2 &= f(t_n+h/2,y_n+h k_1/2) \\
k_3 &= f(t_n+h/2,y_n+h k_2/2) \\
k_4 &= f(t_n+h,y_n+h k_3) \\
y_{n+1} &= y_n + \frac{h}{6}(k_1+2k_2+2k_3+k_4)
\end{aligned}
$$

RK4 swaps in the weighted solution after all four evaluations succeed. If a callback throws, the time, step count and solution stay unchanged. Completed evaluations still count.

### Adams–Bashforth (AB4)

[OdeAdamsBashforth](../ode/fixed/ode_adams_bashforth.tpp) starts with three RK4 steps, saving the first slope of each. With equally spaced samples $f_i=f(t_i,y_i)$, each subsequent step needs just one new evaluation.

$$
y_{n+1}=y_n+\frac{h}{24}(55f_n-59f_{n-1}+37f_{n-2}-9f_{n-3})
$$

History persists across solve calls. A change in step length starts a new sequence with RK4. This includes a shortened `exact` step and the return to the configured timestep. Reset the solver when changing the force law or its parameters so old slopes are discarded.

## Math modules

Arrows point from a building block to selected headers that use it.

```mermaid
flowchart TD
    C["concepts.h<br/>Real · Arithmetic"] --> V["vec2.h · vec3.h<br/>Vec2 · Vec3"]
    C --> S2["vec2_soa.h<br/>Vec2SoA"]
    V --> N["numerical.h<br/>Validation and numerical methods"]
    N --> A["vec.h<br/>Vector algebra"]
    N --> D["distribution.h<br/>Sampling and statistics"]
    N --> S3["vec3_soa.h<br/>Vec3SoA"]
    S3 --> O["ode/core/ode_state.h<br/>State · Derivative"]
    A --> P["grav.h · mechanics.h<br/>Gravity, energy and momentum"]
    A --> K["orbit.h<br/>Keplerian orbital elements"]
    A --> U["kepler.h<br/>Two-body propagation"]
    S3 --> J["jacobi.h<br/>Jacobi coordinates"]
    A --> E["error.h<br/>Absolute, relative and scaled errors"]
```

[Vec3SoA](../math/vec3_soa.h) stores each coordinate in a separate resizable array. The solver uses it for positions, velocities and their derivatives. [Vec2SoA](../math/vec2_soa.h) currently holds exactly three 2D vectors.

`math/ode.h` is an empty placeholder. The solver classes live in [ode/](../ode/ode.h).

### Synchronized WHFast

[JacobiTransform](../math/jacobi.h) takes an ordered mass span and the gravitational constant in matching units. Apply the same transform to positions and velocities. Slot zero represents the system barycenter and drifts freely. Each other slot describes a body relative to the center of mass of the preceding bodies.

[The Kepler solver](../math/kepler.h) advances one relative orbit with `propagate_kepler(position, velocity, mu, dt)`. Supply `transform.gravitational_parameter(i)` for that orbit.

[OdeWHFast](../ode/fixed/ode_whfast.tpp) performs a Kepler half drift, one midpoint interaction kick and a second half drift. It returns synchronized Cartesian coordinates after each step. The callback supplies full accelerations. The kick converts them to Jacobi coordinates and removes the Kepler acceleration already integrated by the drifts.

Place a positive-mass primary first, then order bodies from inner to outer. Use a constant step for long runs and avoid close encounters. The baseline method is second order without symplectic correctors.
