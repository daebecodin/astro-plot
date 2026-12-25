#pragma once

#include "system.h"
#include "direct_gravity.h"

#include <stdexcept>
#include <utility>

namespace nbody
{
    /** The system owns the initial batch. Solvers borrow it when copying their initial state. */
    template<math::Real real>
    System<real>::System(particle::ParticleBatch<real> particles, SystemConfig<real> config)
        : particles_{std::move(particles)}, config_{config}
    {
        if (!valid_config(config_))
            throw std::invalid_argument("Invalid system configuration");

        if (is_empty(particles_))
            throw std::invalid_argument("Empty particle batch");
    }

    /**
     * Newtonian gravity here has no explicit time dependence. Each stage supplies its own
     * positions and velocities, while masses and force settings come from the system.
     */
    template<math::Real real>
    void System<real>::operator()(real, const ode::State<real>& state,
                                  ode::Derivative<real>& out) const
    {
        const bool compatible = valid_size(state) && valid_size(out) && state.size() == particles_.size()
                             && out.size() == state.size();
        if (!compatible)
            throw std::invalid_argument("Incompatible system dimensions");

        const auto& [pos, vel] = state;
        auto& [drdt, dvdt] = out;

        drdt = vel;
        direct_acceleration(pos, particles_.masses(), dvdt, config_.G, config_.softening);
    }
}
