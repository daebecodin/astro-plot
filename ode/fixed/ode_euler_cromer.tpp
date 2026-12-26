#pragma once

#include "ode_euler_cromer.h"

namespace astro::ode
{
    template<math::floating_point real>
    ode_euler_cromer<real>::ode_euler_cromer(real dt)
        : base_type("Euler-Cromer", "Euler-Cromer", dt)
    {
    }

    /**
     * Kick first, then drift with the updated velocity.
     * v_next = v + dt a,  r_next = r + dt v_next.
     */
    template<math::floating_point real>
    void ode_euler_cromer<real>::step_(ode_function<real> auto& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;
        this->evaluate(function, this->t_, this->sol_, slope);

        auto& [pos, vel] = this->sol_;
        add_scaled(vel, slope.dvdt, dt);
        /* slope.drdt still holds the old velocity. */
        add_scaled(pos, vel, dt);
    }
}
