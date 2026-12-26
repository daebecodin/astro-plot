/** @file */
#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/vec3_soa.h"

#include <span>

namespace astro::nbody
{
    /**
     * Update both bodies once per pair in O(N²) time and O(1) extra space.
     * For d = rⱼ − rᵢ, body j contributes G mⱼ d / (|d|² + ε²)^(3/2) to aᵢ.
     * Use finite positions, nonnegative masses (zero for tracers), G > 0 and ε ≥ 0.
     * Supply separate, matching output storage. Discard partial output on failure,
     * including coincident positions with zero softening.
     */
    template<math::floating_point real>
    void direct_acceleration(const vec3_soa<real>& positions,
                             std::span<const real> masses,
                             vec3_soa<real>& acceleration,
                             math::grav::constant_type<real> G,
                             real softening);
}

#include "direct_gravity.tpp"
