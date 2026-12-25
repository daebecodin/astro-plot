/**
 * @file direct_gravity.h
 * @brief Direct Newtonian gravity for particle positions in storage order.
 */
#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/vec3_soa.h"

#include <span>

namespace nbody
{
    /**
     * @brief Evaluate each unordered pair once and update both accelerations.
     * @tparam real Floating-point type of the particle fields.
     * @param positions Finite Cartesian coordinates.
     * @param masses Finite nonnegative masses. Zero denotes a tracer.
     * @param acceleration Separate, preallocated output with one vector per particle.
     * @param G Positive finite gravitational constant in the selected units.
     * @param softening Nonnegative finite softening length.
     * @details For each particle, compute
     * \f[
     * \mathbf a_i = G\sum_{j\ne i} m_j
     * \frac{\mathbf r_j-\mathbf r_i}
     * {(\lVert\mathbf r_j-\mathbf r_i\rVert^2+\epsilon^2)^{3/2}}.
     * \f]
     * Overwrites previous accelerations in O(N²) time and O(1) auxiliary space.
     * @throws std::invalid_argument For invalid inputs, size mismatch or aliased output.
     * @throws std::domain_error If the softened separation is zero. Discard partial output.
     */
    template<math::Real real>
    void direct_acceleration(const Vec3SoA<real>& positions,
                             std::span<const real> masses,
                             Vec3SoA<real>& acceleration,
                             math::grav::constant_type<real> G,
                             real softening);
}

#include "direct_gravity.tpp"
