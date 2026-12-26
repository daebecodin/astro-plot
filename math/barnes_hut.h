#pragma once

#include "physical_validation.h"
#include "vec3.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace astro::math::barnes_hut
{
    /** A distant cell acts as a point mass at its center of mass. */
    template<floating_point real>
    struct monopole
    {
        real mass{};
        vec3<real> center{};
    };

    /** Combine two sources using c = a + (b - a) m_b / (m_a + m_b). Tracers add no mass. */
    template<floating_point real>
    [[nodiscard]] constexpr monopole<real> combine(monopole<real> a, monopole<real> b)
    {
        if (!physical::valid_mass(a.mass) || !physical::valid_mass(b.mass))
            throw std::invalid_argument("Invalid source mass");
        if (numeric::zero(b.mass))
            return a;
        if (numeric::zero(a.mass))
            return b;

        const real total = a.mass + b.mass;
        if (!numeric::finite(total))
            throw std::overflow_error("Barnes-Hut cell mass overflow");

        /* Weight the lighter source to avoid rounding its complement to one. */
        if (numeric::greater_than(b.mass, a.mass))
            std::swap(a, b);
        const auto& [ax, ay, az] = a.center;
        const auto& [bx, by, bz] = b.center;
        const real weight = b.mass / total;
        return {total, {std::lerp(ax, bx, weight),
                        std::lerp(ay, by, weight),
                        std::lerp(az, bz, weight)}};
    }

    /** Accept a distant cell when 2h/d < θ. Always open the target's own cell. */
    template<floating_point real>
    [[nodiscard]] constexpr bool can_approximate(real half_width, real distance,
                                                 real opening_angle, bool contains_target)
    {
        return !contains_target && numeric::positive_finite(distance) &&
               numeric::less_than(half_width / distance, opening_angle / 2);
    }
}
