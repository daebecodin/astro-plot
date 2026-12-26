#pragma once

#include "system.h"
#include "direct_gravity.h"

#include <stdexcept>
#include <utility>

namespace astro::nbody
{
    namespace detail
    {
        template<math::floating_point real>
        system_config<real> resolve_config(const particle::particle_batch<real>& particles,
                                           const system_options<real>& options)
        {
            if (is_empty(particles))
                throw std::invalid_argument("Empty particle batch");

            const auto units = particles.units().value_or(astro::units::si);
            const auto& [softening, gravity, angle, _] = options;
            system_config<real> config{units.G(), softening, gravity, angle};
            if (!valid_config(config))
                throw std::invalid_argument("Invalid system configuration");
            return config;
        }

        /** Shift before taking ownership so an undefined barycenter leaves the batch intact. */
        template<math::floating_point real>
        particle::particle_batch<real> prepare_particles(particle::particle_batch<real>& particles,
                                                        const system_options<real>& options)
        {
            if (options.shift_to_barycentric_frame)
                particles.shift_to_barycentric_frame();

            return std::move(particles);
        }
    }

    template<math::floating_point real>
    system<real>::system(particle::particle_batch<real>&& particles, system_options<real> options)
        : config_{detail::resolve_config(particles, options)},
          particles_{detail::prepare_particles(particles, options)}
    {}

    /** Validate before taking ownership so a failed call preserves all particle storage. */
    template<math::floating_point real>
    std::shared_ptr<const system<real>>
    make_system(particle::particle_batch<real>& particles, system_options<real> options)
    {
        return std::make_shared<const system<real>>(std::move(particles), options);
    }

    /**
     * Newtonian gravity here has no explicit time dependence. Each stage supplies its own
     * positions and velocities, while masses and force settings come from the system.
     */
    template<math::floating_point real>
    void system<real>::operator()(real, const ode::state<real>& state,
                                  ode::derivative<real>& out, barnes_hut<real>& tree) const
    {
        const bool compatible = valid_size(state) && valid_size(out) &&
                                state.size() == particles_.size() && out.size() == state.size();
        if (!compatible)
            throw std::invalid_argument("Incompatible system dimensions");

        const auto& [pos, vel] = state;
        auto& [drdt, dvdt] = out;

        drdt = vel;
        const auto masses = particles_.masses();
        if (config_.gravity == gravity_solver::barnes_hut)
            tree(pos, masses, dvdt, config_.G, config_.softening, config_.opening_angle);
        else
            direct_acceleration(pos, masses, dvdt, config_.G, config_.softening);
    }
}
