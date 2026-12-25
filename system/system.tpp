#pragma once

#include "system.h"
#include "direct_gravity.h"

#include <stdexcept>
#include <utility>

namespace nbody
{
    template<math::Real real>
    System<real>::System(particle::ParticleBatch<real> particles, SystemConfig<real> config)
        : particles_{std::move(particles)}, config_{config}
    {
        if (!valid_config(config_))
            throw std::invalid_argument("Invalid system configuration");

        if (is_empty(particles_))
            throw std::invalid_argument("Empty particle batch");
    }

    template<math::Real real>
    const particle::ParticleBatch<real>& System<real>::particles() const noexcept
    {
        return particles_;
    }

    template<math::Real real>
    const ode::State<real>& System<real>::initial_state() const noexcept
    {
        return particles_.initial_state();
    }

    template<math::Real real>
    const SystemConfig<real>& System<real>::config() const noexcept
    {
        return config_;
    }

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
