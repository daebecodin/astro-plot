#pragma once

#include "system.h"
#include "direct_gravity.h"

#include <stdexcept>
#include <utility>

namespace nbody
{
    namespace detail
    {
        template<math::Real real>
        void check_system(const particle::ParticleBatch<real>& particles, const SystemConfig<real>& config)
        {
            if (!valid_config(config))
                throw std::invalid_argument("Invalid system configuration");

            if (is_empty(particles))
                throw std::invalid_argument("Empty particle batch");
        }
    }

    /** The system owns the initial batch. Solvers borrow it when copying their initial state. */
    template<math::Real real>
    System<real>::System(particle::ParticleBatch<real> particles, SystemConfig<real> config)
        : particles_{std::move(particles)}, config_{config}
    {
        detail::check_system(particles_, config_);
    }

    /** Check before the by-value constructor takes ownership so callers can fix invalid input. */
    template<math::Real real>
    std::shared_ptr<const System<real>>
    make_system(particle::ParticleBatch<real>& particles, SystemConfig<real> config)
    {
        detail::check_system(particles, config);
        return std::make_shared<const System<real>>(std::move(particles), config);
    }

    /**
     * Newtonian gravity here has no explicit time dependence. Each stage supplies its own
     * positions and velocities, while masses and force settings come from the system.
     */
    template<math::Real real>
    void System<real>::operator()(real, const ode::State<real>& state,
                                  ode::Derivative<real>& out, BarnesHut<real>& tree) const
    {
        const bool compatible = valid_size(state) && valid_size(out) && state.size() == particles_.size()
                             && out.size() == state.size();
        if (!compatible)
            throw std::invalid_argument("Incompatible system dimensions");

        const auto& [pos, vel] = state;
        auto& [drdt, dvdt] = out;

        drdt = vel;
        const auto masses = particles_.masses();
        if (config_.gravity == GravitySolver::BarnesHut)
            tree(pos, masses, dvdt, config_.G, config_.softening, config_.opening_angle);
        else
            direct_acceleration(pos, masses, dvdt, config_.G, config_.softening);
    }
}
