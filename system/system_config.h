#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/numerical.h"

namespace nbody
{
    enum class GravitySolver { Direct, BarnesHut };

    /** Gravity parameters in the simulation's unit system. */
    template<math::Real real = double>
    struct SystemConfig
    {
        /** Gravitational constant in the selected unit system. */
        math::grav::constant_type<real> G {math::grav::G};

        /** Gravitational softening length. */
        real softening {};

        GravitySolver gravity = GravitySolver::Direct;
        real opening_angle = real{0.5};
    };

    /** Require finite G > 0 and finite nonnegative softening and opening angle. */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_config(const SystemConfig<real>& config)
    {
        const auto& [G, softening, gravity, angle] = config;

        const bool valid_G = math::numeric::positive_finite(G);
        const bool valid_softening = math::numeric::nonnegative_finite(softening);

        const bool known_solver = gravity == GravitySolver::Direct ||
                                  gravity == GravitySolver::BarnesHut;
        const bool valid_angle = math::numeric::nonnegative_finite(angle);
        return valid_G && valid_softening && known_solver && valid_angle;
    }
}
