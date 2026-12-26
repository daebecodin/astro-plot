#pragma once

#include "ode_rkf_45.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_rkf45<real>::ode_rkf45(real dt)
        : base_type("RKF45", "Fehlberg 4(5)", dt)
    {
    }
}
