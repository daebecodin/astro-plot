#pragma once

#include "ode_whfast.h"
#include "ode/util/whfast.h"

#include <algorithm>
#include <utility>

namespace ode
{
    template<math::Real real>
    OdeWHFast<real>::OdeWHFast(real dt)
        : Base("WHFast", "WHFast", dt)
    {
    }

    template<math::Real real>
    void OdeWHFast<real>::refresh_transform(std::span<const real> masses, Constant G)
    {
        transform_.reset();
        masses_.assign(masses.begin(), masses.end());
        transform_.emplace(masses, G);
        gravity_ = G;
    }

    template<math::Real real>
    void OdeWHFast<real>::prepare_workspace(std::span<const real> masses, Constant G)
    {
        if (masses.size() != this->get_size())
            throw std::invalid_argument("WHFast requires one mass per particle");
        slope_.resize(masses.size());
        if (transform_ && gravity_ == G && std::ranges::equal(masses_, masses))
            return;
        refresh_transform(masses, G);
    }

    template<math::Real real>
    void OdeWHFast<real>::initialize_trial()
    {
        trial_ = this->sol_;
        transform_->to_jacobi(trial_.pos);
        transform_->to_jacobi(trial_.vel);
    }

    template<math::Real real>
    template<typename System>
        requires NBodySystem<System, real>
    void OdeWHFast<real>::kick(const System& system, real dt)
    {
        midpoint_ = trial_;
        whfast::to_inertial(midpoint_, *transform_);
        this->evaluate(system, this->t_ + dt / 2, midpoint_, slope_);
        whfast::kick(trial_, slope_.dvdt, *transform_, dt);
    }

    template<math::Real real>
    template<typename System>
        requires NBodySystem<System, real>
    void OdeWHFast<real>::step_(const System& system, real dt)
    {
        prepare_workspace(system.particles().masses(), system.config().G);
        initialize_trial();
        whfast::drift(trial_, *transform_, dt / 2);
        kick(system, dt);
        whfast::drift(trial_, *transform_, dt / 2);
        whfast::to_inertial(trial_, *transform_);
        std::swap(this->sol_, trial_);
    }
}
