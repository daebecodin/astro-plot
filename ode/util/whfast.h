/** @file whfast.h
 * @brief Synchronized Wisdom–Holman operations in Jacobi coordinates.
 */
#pragma once

#include "math/jacobi.h"
#include "math/kepler.h"
#include "ode/core/ode_state.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace ode::whfast
{
    /// Slot zero is the inertial barycenter, with no Kepler potential.
    template<math::Real real>
    void drift_center(State<real>& state, real dt)
    {
        auto& [pos, vel] = state;
        const auto [x, y, z] = pos.at(0);
        const auto [vx, vy, vz] = vel.at(0);
        pos.set(0, {x + dt * vx, y + dt * vy, z + dt * vz});
    }

    /// Drift each relative orbit under the gravity of its cumulative interior mass.
    template<math::Real real>
    void drift(State<real>& state, const math::orbit::JacobiTransform<real>& transform, real dt)
    {
        drift_center(state, dt);
        for (std::size_t i = 1; i < state.size(); ++i)
        {
            const auto mu = transform.gravitational_parameter(i);
            const auto [q, v] = math::orbit::propagate_kepler(state.pos.at(i), state.vel.at(i), mu, dt);
            state.pos.set(i, q);
            state.vel.set(i, v);
        }
    }

    /// Remove the Kepler acceleration already integrated by the drift.
    /// \f$\mathbf a_I = \mathbf a_J + \mu_i \mathbf q_i / |\mathbf q_i|^3\f$.
    template<math::Real real>
    Vec3<real> interaction(const Vec3<real>& q, const Vec3<real>& acceleration, real mu)
    {
        const auto& [x, y, z] = q;
        const auto& [ax, ay, az] = acceleration;
        const real r = math::vec::magnitude(q);
        if (!math::numeric::positive_finite(r))
            throw std::domain_error("Invalid Jacobi separation");
        const real scale = mu / r / r / r;
        return {ax + scale * x, ay + scale * y, az + scale * z};
    }

    /// The callback supplies full inertial accelerations, including the innermost pair.
    template<math::Real real>
    void kick(State<real>& state, Vec3SoA<real>& acceleration,
              const math::orbit::JacobiTransform<real>& transform, real dt)
    {
        transform.to_jacobi(acceleration);
        for (std::size_t i = 1; i < state.size(); ++i)
        {
            const auto mu = transform.gravitational_parameter(i);
            acceleration.set(i, interaction(state.pos.at(i), acceleration.at(i), mu));
        }
        add_scaled(state.vel, acceleration, dt);
    }

    /// Reconstruct the full Cartesian state for the callback or the caller.
    template<math::Real real>
    void to_inertial(State<real>& state, const math::orbit::JacobiTransform<real>& transform)
    {
        transform.to_inertial(state.pos);
        transform.to_inertial(state.vel);
    }
}
