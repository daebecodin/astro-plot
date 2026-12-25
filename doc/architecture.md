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
- `OdeEuler`, `OdeEulerCromer` and `OdeLeapfrog` privately inherit `OdeRK`. `OdeRK4` and all four embedded methods privately inherit both `OdeRK` and `OdeERK`.
- The base supports initialization and validation. Each method fixes its stage count internally. [OdeRK](../ode/util/ode_rk.h) reuses one derivative buffer per stage and resizes it when the particle count changes. Forward Euler and Euler–Cromer each evaluate the derivatives once per step. Forward Euler advances position with the initial velocity. Euler–Cromer uses the updated velocity.
- [Leapfrog](../ode/fixed/ode_leapfrog.h) uses two acceleration evaluations and one derivative buffer. It applies a half kick, a full drift and a second half kick to a trial state. The solver swaps in that state only after both evaluations succeed. Use this method for accelerations independent of velocity.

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

### Classical Runge–Kutta (RK4)

[OdeRK4](../ode/fixed/ode_rk_4.tpp) stores four slopes in `OdeRK<real, 4>`. [OdeERK](../ode/util/ode_erk.h) reuses one trial state. Each trial starts from the same particle positions and velocities $y_n=(\mathbf r_n,\mathbf v_n)$. The callback supplies both derivatives $f=(\dot{\mathbf r},\dot{\mathbf v})$.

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

History persists across solve calls. A change in step length starts a new sequence with RK4. This includes a shortened `Exact` step and the return to the configured timestep. Reset the solver when changing the force law or its parameters so old slopes are discarded.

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
