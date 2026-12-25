#pragma once

#include "ode_euler.h"

namespace ode
{
    template<math::Real real>
    OdeEuler<real>::OdeEuler(real dt)
        : Base("Euler", "Forward Euler", dt)
    {
    }

    template<math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeEuler<real>::step_(Function& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;
        this->evaluate(function, this->t_, this->sol_, slope);
        add_scaled(this->sol_, slope, dt);
    }
}
