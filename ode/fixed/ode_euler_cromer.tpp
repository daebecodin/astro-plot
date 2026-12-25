#pragma once

#include "ode_euler_cromer.h"

namespace ode
{
    template<math::Real real>
    OdeEulerCromer<real>::OdeEulerCromer(real dt)
        : Base("Euler-Cromer", "Euler-Cromer", dt)
    {
    }

    template<math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeEulerCromer<real>::step_(Function& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;
        this->evaluate(function, this->t_, this->sol_, slope);

        auto& [pos, vel] = this->sol_;
        add_scaled(vel, slope.dvdt, dt);
        add_scaled(pos, vel, dt);
    }
}
