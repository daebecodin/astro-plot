#pragma once

#include "ode_euler.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_euler<real>::ode_euler(real dt)
        : base_type("Euler", "Forward Euler", dt)
    {
    }

    /**
     * Evaluate both derivatives at the old state before updating either field.
     * r_next = r + dt v,  v_next = v + dt a.
     */
    template<math::floating_point real>
    void ode_euler<real>::step_(ode_function<real> auto& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;
        this->evaluate(function, this->t_, this->sol_, slope);
        add_scaled(this->sol_, slope, dt);
    }
}
