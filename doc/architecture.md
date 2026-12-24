# N-body solver architecture

These decisions can evolve. Ask the project owner for approval before changing them.

## Simulation ownership

**Agreed design · planned**  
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

Each simulation holds a `std::shared_ptr<const System<real>>` and selects its integrator at compile time. The system stays alive until the last shared owner releases it. Keep any mutable aliases read-only during runs.

Each integrator starts with a copy of the initial state. The simulation passes the system to the integrator for derivative evaluations and controls what gets recorded.

## Current ODE class layout

**Source snapshot · Phase 2.4**  
Arrows point from public base classes to derived classes. Grouped boxes list sibling classes.

```mermaid
flowchart TD
    B[OdeBase] --> F[OdeFixed]
    B --> A[OdeAdaptive]
    A --> E[OdeEmbedded]
    F --> M["OdeEuler · OdeEulerCromer<br/>OdeLeapfrog · OdeRK4<br/>OdeAdamsBashforth · OdeWHFast"]
    E --> N["OdeRKF45 · OdeRKF78<br/>OdeDoPri54 · OdeVern65"]
```

- [OdeBase](../ode/core/ode_base.h) owns the current [State](../ode/core/ode_state.h), time, timestep and counters. `Derivative` holds velocities and accelerations.
- `OdeEuler` privately inherits `OdeRK`. `OdeRK4` and all four embedded methods privately inherit both `OdeRK` and `OdeERK`.
- The base supports initialization and validation. The stepping algorithms and workspaces are still empty.

## Fixed-step integration

[OdeFixed](../ode/core/ode_fixed.h) continues from the current state. Each call preserves the configured timestep and accumulates step and evaluation counts.

**The default can take zero steps.** `solve_fixed` uses `FixedStepNearest`. A duration shorter than half the configured timestep can leave the clock and state unchanged. Ties favor the earlier time. Select `EndpointPolicy::Exact` when reaching the requested time matters.

With a timestep of 1.0, each example below starts at time zero.

| Call | Final time |
|---|---:|
| `solver.solve_fixed(system, 0.4)` | 0.0 |
| `solver.solve_fixed(system, 0.4, ode::EndpointPolicy::Exact)` | 0.4 |
| `solver.solve_steps(system, 3)` | 3.0 |

Only `Exact` can shorten the last step. Use `FixedStepBefore` to stay at or before the target, or `FixedStepAfter` to reach or pass it.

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
    A --> E["error.h<br/>Absolute, relative and scaled errors"]
```

[Vec3SoA](../math/vec3_soa.h) stores each coordinate in a separate resizable array. The solver uses it for positions, velocities and their derivatives. [Vec2SoA](../math/vec2_soa.h) currently holds exactly three 2D vectors.

`math/ode.h` is an empty placeholder. The solver classes live in [ode/](../ode/ode.h).
