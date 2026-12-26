#pragma once

#include "ode_vern_65.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_vern65<real>::ode_vern65(real dt)
        : base_type("Vern65", "Verner 6(5)", dt)
    {
    }
}
