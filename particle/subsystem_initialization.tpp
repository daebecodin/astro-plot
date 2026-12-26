#pragma once

#include "particle_batch.h"
#include "math/mechanics.h"

#include <numeric>

namespace astro::particle
{
    template<math::floating_point real>
    template<typename Axis>
    std::vector<particle_id> particle_batch<real>::add(
        const particle_batch& subsystem, const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        if (!primary_)
            throw std::invalid_argument("Orbital initialization requires a primary");
        return add(*primary_, subsystem, orbit);
    }

    /** Remove the source frame before placing each member in the destination frame. */
    template<math::floating_point real>
    template<typename Axis>
    std::vector<particle_id> particle_batch<real>::add(
        particle_id primary, const particle_batch& subsystem,
        const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        if (this == &subsystem)
            throw std::invalid_argument("Cannot insert a batch into itself");
        if (units_.value_or(units::si) != subsystem.units_.value_or(units::si))
            throw std::invalid_argument("Subsystem and destination units must match");

        const auto masses = subsystem.masses();
        const auto& [pos, vel] = subsystem.initial_state();
        const auto [x, y, z] = math::mech::center_of_mass(masses, pos);
        const auto [vx, vy, vz] = math::mech::center_of_mass_velocity(masses, vel);
        const auto total = std::accumulate(masses.begin(), masses.end(), real{});
        const auto [center, drift] = orbital_state(primary, total, orbit);

        return add_many(subsystem.size(), [&](auto i)
        {
            auto body = get_particle(subsystem, subsystem.ids_[i]);
            const auto offset = detail::translate(body.position, {-x, -y, -z});
            const auto motion = detail::translate(body.velocity, {-vx, -vy, -vz});
            body.position = detail::translate(offset, center);
            body.velocity = detail::translate(motion, drift);
            return add(body);
        });
    }
}
