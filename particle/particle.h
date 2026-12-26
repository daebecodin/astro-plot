#pragma once

#include "math/concepts.h"
#include "math/quantity.h"
#include "math/orbit.h"
#include "math/vec3.h"

#include <string>

namespace astro::particle
{
    /** A body can be placed on different orbits without duplicating its properties. */
    struct body_properties
    {
        std::string name;
        mass_input mass{};
        length_input radius{};
    };

    /** Input only. The batch stores the resolved Cartesian state. */
    template<math::floating_point real = double>
    struct orbital_body
    {
        body_properties body;
        math::orbit::orbital_elements<real, length_input> orbit;
    };

    /** Initial physical properties of one particle. */
    template<math::floating_point real = double>
    struct particle
    {
        std::string name;       /**< User-defined particle name. */
        real mass {};           /**< Gravitational mass. */
        real radius {};         /**< Physical radius. */
        vec3<real> position {}; /**< Initial Cartesian position. */
        vec3<real> velocity {}; /**< Initial Cartesian velocity. */
    };
}
