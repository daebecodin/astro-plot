#pragma once

#include "ode_dopri_54.h"

namespace ode
{
    template<math::Real real>
    OdeDoPri54<real>::OdeDoPri54(real dt)
        : Base("DoPri54", "Dormand-Prince 5(4)", dt)
    {
    }
}
