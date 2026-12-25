#pragma once

#include "math/concepts.h"
#include "math/grav.h"
#include "math/numerical.h"

namespace nbody
{
    /**
     * @brief Physical parameters of an N-body system.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    struct SystemConfig
    {
        /// Gravitational constant in the selected unit system.
        math::grav::constant_type<real> G {math::grav::G};

        /// Gravitational softening length.
        real softening {};
    };

    /**
     * @brief Validate the physical system configuration.
     * @param config Configuration to validate.
     * @return True when G is positive and finite and
     *         softening is nonnegative and finite.
     */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_config(const SystemConfig<real>& config)
    {
        const auto& [G, softening] = config;

        const bool valid_G = math::numeric::positive_finite(G);
        const bool valid_softening = math::numeric::nonnegative_finite(softening);

        return valid_G && valid_softening;
    }
}
