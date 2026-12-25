#pragma once

#include "ode_rk_4.h"

#include <utility>

namespace ode
{
    template<math::Real real>
    OdeRK4<real>::OdeRK4(real dt)
        : Base("RK4", "RK4", dt)
    {
    }

    /** Build each stage from the same initial state, y_stage = y₀ + offset × previous. */
    template<math::Real real>
    template<typename Function>
    void OdeRK4<real>::stage(Function& function, const Derivative<real>& previous,
                             real offset, Derivative<real>& next)
    {
        this->prepare_trial(this->sol_, previous, offset);
        this->evaluate(function, this->t_ + offset, this->trial_, next);
    }

    /** Apply the RK4 weights (1, 2, 2, 1) × dt / 6 to both position and velocity. */
    template<math::Real real>
    void OdeRK4<real>::combine(real dt)
    {
        auto& [k1, k2, k3, k4] = this->k_;
        /* Accumulate the weighted slopes before publishing the new solution. */
        this->prepare_trial(this->sol_, k1, dt / real{6});
        add_scaled(this->trial_, k2, dt / real{3});
        add_scaled(this->trial_, k3, dt / real{3});
        add_scaled(this->trial_, k4, dt / real{6});
        std::swap(this->sol_, this->trial_);
    }

    /**
     * The midpoint stages share a time but use different trial states.
     * k₂ uses the initial slope k₁, then k₃ uses the updated midpoint slope k₂.
     */
    template<math::Real real>
    void OdeRK4<real>::step_(OdeFunction<real> auto& function, real dt)
    {
        this->prepare_workspace(this->get_size());
        auto& [k1, k2, k3, k4] = this->k_;
        const real half = dt / real{2};
        this->evaluate(function, this->t_, this->sol_, k1);
        stage(function, k1, half, k2);
        stage(function, k2, half, k3);
        stage(function, k3, dt, k4);
        combine(dt);
    }
}
