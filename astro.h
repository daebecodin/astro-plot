#pragma once

#include "analysis/conservation.h"
#include "analysis/orbital.h"
#include "math/units.h"
#include "ode/ode.h"
#include "presets/presets.h"
#include "simulation/simulation.h"

/** Double-precision defaults for applications. The underlying templates remain available. */
namespace astro
{
    using real = double;
    using fixed = ode::fixed<real>;
    using adaptive = ode::adaptive<real>;
    using embedded = ode::embedded<real>;

    using particle::body_properties;
    using particle::particle_id;
    using body = particle::particle<real>;
    using orbital_elements = math::orbit::orbital_elements<real, length_input>;
    using orbital_body = particle::orbital_body<real>;
    using particle_batch = particle::particle_batch<real>;
    using recorder = nbody::recorder<real>;
    using trajectory = nbody::trajectory<real>;

    using nbody::diagnostic_options;
    using diagnostic_history = nbody::diagnostic_history<real>;
    using nbody::gravity_solver;
    using nbody::record_options;
    using nbody::simulation;
    using nbody::make_simulation;
    using nbody::make_system;
    using system_options = nbody::system_options<real>;
}
