/** @file */
/* Synchronized Wisdom–Holman steps in Jacobi coordinates. */
#pragma once

#include "math/jacobi.h"
#include "math/kepler.h"
#include "ode/core/ode_state.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace astro::ode::whfast
{
    /** Slot zero is the inertial barycenter, with no Kepler potential. */
    template<math::floating_point real>
    void drift_center(state<real>& state, real dt)
    {
        auto& [pos, vel] = state;
        const auto [x, y, z] = pos.at(0);
        const auto [vx, vy, vz] = vel.at(0);
        pos.set(0, {x + dt * vx, y + dt * vy, z + dt * vz});
    }

    /** Drift each relative orbit under the gravity of its cumulative interior mass. */
    template<math::floating_point real>
    void drift(state<real>& state, const math::orbit::jacobi_transform<real>& transform, real dt)
    {
        drift_center(state, dt);
        auto& [pos, vel] = state;
        for (std::size_t i = 1; i < state.size(); ++i)
        {
            const auto mu = transform.gravitational_parameter(i);
            const auto [q, v] = math::orbit::propagate_kepler(pos.at(i), vel.at(i), mu, dt);
            pos.set(i, q);
            vel.set(i, v);
        }
    }

    /**
     * Remove the Kepler acceleration already integrated by the drift.
     * a_I = a_J + μᵢ qᵢ / |qᵢ|³.
     */
    template<math::floating_point real>
    vec3<real> interaction(const vec3<real>& q, const vec3<real>& acceleration, real mu)
    {
        const auto& [x, y, z] = q;
        const auto& [ax, ay, az] = acceleration;
        const real r = math::vec::magnitude(q);
        if (!numeric::positive_finite(r))
            throw std::domain_error("Invalid Jacobi separation");
        const real scale = mu / r / r / r;
        return {ax + scale * x, ay + scale * y, az + scale * z};
    }

    /** The callback supplies full inertial accelerations, including the innermost pair. */
    template<math::floating_point real>
    void kick(state<real>& state, vec3_soa<real>& acceleration,
              const math::orbit::jacobi_transform<real>& transform, real dt)
    {
        auto& [pos, vel] = state;
        transform.to_jacobi(acceleration);
        for (std::size_t i = 1; i < state.size(); ++i)
        {
            const auto mu = transform.gravitational_parameter(i);
            acceleration.set(i, interaction(pos.at(i), acceleration.at(i), mu));
        }
        add_scaled(vel, acceleration, dt);
    }

    /** Reconstruct the full Cartesian state for the callback or the caller. */
    template<math::floating_point real>
    void to_inertial(state<real>& state, const math::orbit::jacobi_transform<real>& transform)
    {
        auto& [pos, vel] = state;
        transform.to_inertial(pos);
        transform.to_inertial(vel);
    }
}
