#pragma once

#include "physical_validation.h"
#include "vec3.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace math::barnes_hut
{
    /** A distant cell acts as a point mass at its center of mass. */
    template<Real real>
    struct Monopole
    {
        real mass{};
        Vec3<real> center{};
    };

    /** Combine two sources using c = a + (b - a) m_b / (m_a + m_b). Tracers add no mass. */
    template<Real real>
    [[nodiscard]] constexpr Monopole<real> combine(Monopole<real> a, Monopole<real> b)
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
        const real weight = b.mass / total;
        return {total, {std::lerp(a.center.x, b.center.x, weight),
                        std::lerp(a.center.y, b.center.y, weight),
                        std::lerp(a.center.z, b.center.z, weight)}};
    }

    /** Accept a distant cell when 2h/d < θ. Always open the target's own cell. */
    template<Real real>
    [[nodiscard]] constexpr bool can_approximate(real half_width, real distance,
                                                 real opening_angle, bool contains_target)
    {
        return !contains_target && numeric::positive_finite(distance) &&
               numeric::less_than(half_width / distance, opening_angle / 2);
    }
}
