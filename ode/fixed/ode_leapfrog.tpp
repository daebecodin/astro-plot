#pragma once

#include "ode_leapfrog.h"
#include <utility>

namespace ode
{
    template<math::Real real>
    OdeLeapfrog<real>::OdeLeapfrog(real dt)
        : Base("Leapfrog", "Leapfrog", dt)
    {
    }

    namespace detail
    {
        template<math::Real real>
        void kick_and_drift(State<real>& state, const Derivative<real>& slope, real dt)
        {
            auto& [pos, vel] = state;
            add_scaled(vel, slope.dvdt, dt / real{2});
            add_scaled(pos, vel, dt);
        }
    }

    template<math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeLeapfrog<real>::step_(Function& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [slope] = this->k_;

        this->evaluate(function, this->t_, this->sol_, slope);
        trial_ = this->sol_;
        detail::kick_and_drift(trial_, slope, dt);

        this->evaluate(function, this->t_ + dt, trial_, slope);
        add_scaled(trial_.vel, slope.dvdt, dt / real{2});
        std::swap(this->sol_, trial_);
    }
}
