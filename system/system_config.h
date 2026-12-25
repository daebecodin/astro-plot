#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/numerical.h"

namespace nbody
{
    /** Gravity parameters in the simulation's unit system. */
    template<math::Real real = double>
    struct SystemConfig
    {
        /** Gravitational constant in the selected unit system. */
        math::grav::constant_type<real> G {math::grav::G};

        /** Gravitational softening length. */
        real softening {};
    };

    /** Require finite G > 0 and finite softening ≥ 0. */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_config(const SystemConfig<real>& config)
    {
        const auto& [G, softening] = config;

        const bool valid_G = math::numeric::positive_finite(G);
        const bool valid_softening = math::numeric::nonnegative_finite(softening);

        return valid_G && valid_softening;
    }
}
