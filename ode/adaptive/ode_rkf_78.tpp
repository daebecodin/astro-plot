#pragma once

#include "ode_rkf_78.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_rkf78<real>::ode_rkf78(real dt)
        : base_type("RKF78", "Fehlberg 7(8)", dt)
    {
    }
}
