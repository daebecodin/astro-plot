#pragma once

#include "ode_rkf_45.h"

namespace ode
{
    template<math::Real real>
    OdeRKF45<real>::OdeRKF45(real dt)
        : Base("RKF45", "Fehlberg 4(5)", dt)
    {
    }
}
