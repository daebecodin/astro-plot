/** @file */
#pragma once

#include "concepts.h"
#include "numerical.h"

namespace astro::math::physical
{
    /** A zero-mass particle may act as a tracer. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_mass(real mass) noexcept
    {
        return numeric::nonnegative_finite(mass);
    }

    /** Point particles have zero radius. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_radius(real radius) noexcept
    {
        return numeric::nonnegative_finite(radius);
    }

    /** Zero softening selects the unsoftened force law. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_softening(real softening) noexcept
    {
        return numeric::nonnegative_finite(softening);
    }

    /** Require a finite, positive gravitational constant. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_gravitational_constant(real G) noexcept
    {
        return numeric::positive_finite(G);
    }

    /** Jacobi coordinates require a massive primary. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_primary_mass(real mass) noexcept
    {
        return numeric::positive_finite(mass);
    }

    /** The center of mass requires a finite, positive total mass. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_total_mass(real mass) noexcept
    {
        return numeric::positive_finite(mass);
    }

    /** Check the separation and gravitational parameter of a relative orbit. */
    template<floating_point real>
    [[nodiscard]] constexpr bool valid_orbital_parameters(real radius, real mu) noexcept
    {
        return numeric::all_positive_finite(radius, mu);
    }
}
