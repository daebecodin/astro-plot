#pragma once

#include "particle_batch.h"
#include "math/mechanics.h"
#include "math/grav.h"
#include "math/quantity.h"

#include <cmath>
#include <limits>
#include <tuple>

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

        /** A recovered bound orbit carries both values. Keep its axis if they agree. */
        template<math::floating_point real, typename Period>
        real resolve_axis(real axis, const std::optional<Period>& period, real mu,
                          const unit_system& scales)
        {
            if (!period)
                return axis;

            const auto time = astro::resolve<real>(*period, scales);
            const auto derived = math::orbit::semi_major_axis_from_period(time, mu);
            if (numeric::zero(axis))
                return derived;

            const auto tolerance = 16 * std::numeric_limits<real>::epsilon() * derived;
            if (!numeric::less_than_or_equal(std::abs(axis - derived), tolerance))
                throw std::invalid_argument("Semi-major axis and orbital period disagree");
            return axis;
        }

        /** Convert the relative orbit using the combined gravitational parameter. */
        template<math::floating_point real, typename Axis>
        auto relative_state(const math::orbit::orbital_elements<real, Axis>& orbit,
                            real mu, const unit_system& scales)
        {
            const auto& [semi_major_axis, eccentricity, inclination, ascending_node,
                         periapsis, true_anomaly, period] = orbit;
            const auto length = astro::resolve<real>(semi_major_axis, scales);
            const auto axis = resolve_axis(length, period, mu, scales);
            return math::orbit::keplerian_to_cartesian(
                axis, eccentricity, inclination, ascending_node, periapsis, true_anomaly, mu);
        }
    }

    template<math::floating_point real>
    particle<real> particle_batch<real>::resolve(const body_properties& body) const
    {
        const auto& [name, mass, radius] = body;
        const auto scales = units_.value_or(astro::units::si);
        return {name, mass.resolve<real>(scales), radius.resolve<real>(scales)};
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
    auto particle_batch<real>::orbital_state(
        particle_id primary, real mass, const math::orbit::orbital_elements<real, Axis>& orbit) const
    {
        const auto slot = slot_for(primary);
        detail::check_primary(masses_[slot]);
        const auto scales = units_.value_or(astro::units::si);
        const auto mu = math::grav::gravitational_parameter(masses_[slot], mass, scales.G());
        const auto [position, velocity] = detail::relative_state(orbit, mu, scales);

        const auto& [pos, vel] = initial_state_;
        return std::pair{detail::translate(position, pos.at(slot)),
                         detail::translate(velocity, vel.at(slot))};
    }

    template<math::floating_point real>
    template<typename Axis>
    particle_id particle_batch<real>::add(particle_id primary, const body_properties& body,
                                         const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        auto result = resolve(body);
        std::tie(result.position, result.velocity) = orbital_state(primary, result.mass, orbit);
        return add(result);
    }

    /** Initialize a pair at rest about its own barycenter. Leave the default primary alone. */
    template<math::floating_point real>
    template<typename Axis>
    std::pair<particle_id, particle_id> particle_batch<real>::add_binary(
        const body_properties& first, const body_properties& second,
        const math::orbit::orbital_elements<real, Axis>& orbit)
    {
        auto a = resolve(first);
        auto b = resolve(second);
        const auto scales = units_.value_or(astro::units::si);
        const auto mu = math::grav::gravitational_parameter(a.mass, b.mass, scales.G());
        const auto [position, velocity] = detail::relative_state(orbit, mu, scales);

        std::tie(a.position, b.position) = math::mech::barycentric_pair(position, a.mass, b.mass);
        std::tie(a.velocity, b.velocity) = math::mech::barycentric_pair(velocity, a.mass, b.mass);
        return insert_group([&] { return std::pair{add(a), add(b)}; });
    }

    /** Subtract the barycenter and bulk velocity without pinning any particle. */
    template<math::floating_point real>
    void particle_batch<real>::shift_to_barycentric_frame()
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
