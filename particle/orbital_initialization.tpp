#pragma once

#include "particle_batch.h"
#include "math/mechanics.h"
#include "math/grav.h"

namespace astro::particle
{
    namespace detail
    {
        template<math::floating_point real>
        void check_primary(real mass)
        {
            if (!math::physical::valid_primary_mass(mass))
                throw std::invalid_argument("Primary requires a positive finite mass");
        }

        template<math::floating_point real>
        vec3<real> translate(vec3<real> point, vec3<real> offset)
        {
            const auto [x, y, z] = point;
            const auto [dx, dy, dz] = offset;
            return {x + dx, y + dy, z + dz};
        }
    }

    template<math::floating_point real>
    particle<real> particle_batch<real>::resolve(const body_properties& body) const
    {
        const auto scales = units_.value_or(astro::units::si());
        return {body.name, body.mass.resolve<real>(scales), body.radius.resolve<real>(scales)};
    }

    template<math::floating_point real>
    particle_id particle_batch<real>::set_primary(particle_id id)
    {
        detail::check_primary(masses_[slot_for(id)]);
        primary_ = id;
        return id;
    }

    template<math::floating_point real>
    particle_id particle_batch<real>::set_primary(const body_properties& body)
    {
        return set_primary(resolve(body));
    }

    /** Only the reference for future additions changes. Existing bodies remain in place. */
    template<math::floating_point real>
    template<std::same_as<particle<real>> body_type>
    particle_id particle_batch<real>::set_primary(const body_type& body)
    {
        detail::check_primary(body.mass);
        primary_ = add(body);
        return *primary_;
    }

    template<math::floating_point real>
    template<typename Axis>
    particle_id particle_batch<real>::add(const body_properties& body,
                                         const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        if (!primary_)
            throw std::invalid_argument("Orbital initialization requires a primary");
        return add(*primary_, body, orbit);
    }

    /** Convert the relative orbit using μ = G(M + m), then restore the primary's motion. */
    template<math::floating_point real>
    template<typename Axis>
    particle_id particle_batch<real>::add(particle_id primary, const body_properties& body,
                                         const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        const auto slot = slot_for(primary);
        detail::check_primary(masses_[slot]);
        auto result = resolve(body);
        const auto scales = units_.value_or(astro::units::si());
        const auto gravity = scales.G();
        const auto total =
            static_cast<math::grav::constant_type<real>>(masses_[slot]) + result.mass;
        const auto mu = numeric::checked_cast<real>(gravity * total);
        const auto axis = [&]() -> real
        {
            if constexpr (std::same_as<Axis, length_input>)
                return orbit.semi_major_axis.template resolve<real>(scales);
            else
                return orbit.semi_major_axis;
        }();
        const auto [position, velocity] = math::orbit::keplerian_to_cartesian(
            axis, orbit.eccentricity, orbit.inclination,
            orbit.longitude_of_ascending_node, orbit.argument_of_periapsis,
            orbit.true_anomaly, mu);

        const auto& [pos, vel] = initial_state_;
        result.position = detail::translate(position, pos.at(slot));
        result.velocity = detail::translate(velocity, vel.at(slot));
        return add(result);
    }

    /** Subtract the barycenter and bulk velocity without pinning any particle. */
    template<math::floating_point real>
    void particle_batch<real>::move_to_center_of_mass()
    {
        auto& [pos, vel] = initial_state_;
        const auto [x, y, z] = math::mech::center_of_mass(masses(), pos);
        const auto [vx, vy, vz] = math::mech::center_of_mass_velocity(masses(), vel);
        for (std::size_t i = 0; i < size(); ++i)
        {
            pos.set(i, detail::translate(pos.at(i), {-x, -y, -z}));
            vel.set(i, detail::translate(vel.at(i), {-vx, -vy, -vz}));
        }
    }
}
