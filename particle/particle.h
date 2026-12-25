#pragma once

#include "math/concepts.h"
#include "math/vec3.h"

#include <string>

namespace particle
{
    /**
     * @brief Initial physical properties of a particle.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    struct Particle
    {
        std::string name;       ///< User-defined particle name.
        real mass {};           ///< Gravitational mass.
        real radius {};         ///< Physical radius.
        Vec3<real> position {}; ///< Initial Cartesian position.
        Vec3<real> velocity {}; ///< Initial Cartesian velocity.
    };
}
