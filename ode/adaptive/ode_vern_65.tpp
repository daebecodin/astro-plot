#pragma once

namespace ode
{
    template<math::Real real>
    OdeVern65<real>::OdeVern65(real dt)
        : Base("Vern65", "Verner 6(5)", dt)
    {
    }
}
