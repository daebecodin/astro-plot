#pragma once

#include "ode_dopri_54.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_dopri54<real>::ode_dopri54(real dt)
        : base_type("DoPri54", "Dormand-Prince 5(4)", dt)
    {
    }
}
