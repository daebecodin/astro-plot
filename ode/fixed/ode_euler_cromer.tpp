#pragma once

#include "ode_euler_cromer.h"

namespace ode
{
    template<math::Real real>
    OdeEulerCromer<real>::OdeEulerCromer(real dt)
        : Base("Euler-Cromer", "Euler-Cromer", dt)
    {
    }

    /**
     * Kick first, then drift with the updated velocity.
     * v_next = v + dt a,  r_next = r + dt v_next.
     */
    template<math::Real real>
    void OdeEulerCromer<real>::step_(OdeFunction<real> auto& function, real dt)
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
