#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/numerical.h"

namespace astro::nbody
{
    enum class gravity_solver { direct, barnes_hut };

    /** User choices independent of the particle unit system. */
    template<math::floating_point real = double>
    struct system_options
    {
        real softening{};
        gravity_solver gravity = gravity_solver::direct;
        real opening_angle = real{0.5};

        /** Subtract the initial center-of-mass position and velocity once. */
        bool shift_to_barycentric_frame = false;
    };

    /** Gravity parameters in the simulation's unit system. */
    template<math::floating_point real = double>
    struct system_config
    {
        /** Gravitational constant in the selected unit system. */
        math::grav::constant_type<real> G {math::grav::G};

        /** Gravitational softening length. */
        real softening {};

        gravity_solver gravity = gravity_solver::direct;
        real opening_angle = real{0.5};
    };

    /** Require finite G > 0 and finite nonnegative softening and opening angle. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool valid_config(const system_config<real>& config)
    {
        const auto& [G, softening, gravity, angle] = config;

        const bool valid_G = numeric::positive_finite(G);
        const bool valid_softening = numeric::nonnegative_finite(softening);

        const bool known_solver = gravity == gravity_solver::direct ||
                                  gravity == gravity_solver::barnes_hut;
        const bool valid_angle = numeric::nonnegative_finite(angle);
        return valid_G && valid_softening && known_solver && valid_angle;
    }
}
