#pragma once

#include "ode_euler.h"

namespace ode
{
    template<math::Real real>
    OdeEuler<real>::OdeEuler(real dt)
        : Base("Euler", "Forward Euler", dt)
    {
    }

    /**
     * Evaluate both derivatives at the old state before updating either field.
     * r_next = r + dt v,  v_next = v + dt a.
     */
    template<math::Real real>
    void OdeEuler<real>::step_(OdeFunction<real> auto& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;
        this->evaluate(function, this->t_, this->sol_, slope);
        add_scaled(this->sol_, slope, dt);
    }
}
