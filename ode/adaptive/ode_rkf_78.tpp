#pragma once

namespace ode
{
    template<math::Real real>
    OdeRKF78<real>::OdeRKF78(real dt)
        : Base("RKF78", "Fehlberg 7(8)", dt)
    {
    }
}
