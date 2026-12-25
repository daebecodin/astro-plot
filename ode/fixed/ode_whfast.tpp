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

    /** Invalidate the old transform first so a failed rebuild cannot leave stale coefficients. */
    template<math::Real real>
    void OdeWHFast<real>::refresh_transform(std::span<const real> masses, Constant G)
    {
        transform_.reset();
        masses_.assign(masses.begin(), masses.end());
        transform_.emplace(masses, G);
        gravity_ = G;
    }

    /** Jacobi mass fractions and Kepler parameters depend on the ordered masses and G. */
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

    /** Apply the same linear coordinate change to positions and velocities on a working copy. */
    template<math::Real real>
    void OdeWHFast<real>::initialize_trial()
    {
        trial_ = this->sol_;
        transform_->to_jacobi(trial_.pos);
        transform_->to_jacobi(trial_.vel);
    }

    /**
     * Evaluate the full inertial gravity at the midpoint. The kick converts it to Jacobi
     * coordinates and removes the Kepler acceleration already covered by the drifts.
     */
    template<math::Real real>
    void OdeWHFast<real>::kick(const NBodySystem<real> auto& system, real dt)
    {
        midpoint_ = trial_;
        whfast::to_inertial(midpoint_, *transform_);
        this->evaluate(system, this->t_ + dt / 2, midpoint_, slope_);
        whfast::kick(trial_, slope_.dvdt, *transform_, dt);
    }

    /**
     * A half drift on each side of the full interaction kick gives a symmetric step.
     * Return to Cartesian coordinates before replacing the solver state.
     */
    template<math::Real real>
    void OdeWHFast<real>::step_(const NBodySystem<real> auto& system, real dt)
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
