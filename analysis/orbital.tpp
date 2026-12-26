#pragma once

#include "orbital.h"

#include <limits>

namespace astro::analysis::detail
{
    namespace orbit = math::orbit::detail;

    /** Borrow coordinates and compute only the relative vectors a measurement needs. */
    template<math::floating_point real>
    struct pair_view
    {
        real time;
        vec3_soa_view<real> positions;
        std::optional<vec3_soa_view<real>> velocities;
        std::size_t reference, target;
        std::optional<real> gravity;

        vec3<real> relative(const vec3_soa_view<real>& field) const
        {
            const auto [x, y, z] = field.at(reference);
            const auto [tx, ty, tz] = field.at(target);
            return {tx - x, ty - y, tz - z};
        }

        auto position() const { return relative(positions); }

        auto velocity() const
        {
            if (!velocities)
                throw std::invalid_argument("This measurement requires recorded velocities");
            return relative(*velocities);
        }

        real mu() const
        {
            if (!gravity)
                throw std::invalid_argument("Orbital elements require matching particle metadata");
            if (!numeric::positive_finite(*gravity))
                throw std::domain_error("Orbital elements require positive finite gravity");
            return *gravity;
        }

        auto angular_momentum() const { return math::vec::cross(position(), velocity()); }
        auto normal() const { return orbit::orbital_normal(position(), velocity()); }
        auto inclination() const { return orbit::inclination(normal()); }

        auto energy() const
        {
            return math::orbit::specific_orbital_energy(position(), velocity(), mu());
        }

        /** A parabolic orbit has infinite axis. Only bound orbits have a period. */
        real axis() const
        {
            const real value = energy();
            if (numeric::zero(value))
                return std::numeric_limits<real>::infinity();
            return math::orbit::semi_major_axis(mu(), value);
        }

        std::optional<real> period() const
        {
            const real value = energy();
            if (numeric::nonnegative_finite(value))
                return std::nullopt;
            return math::orbit::orbital_period(math::orbit::semi_major_axis(mu(), value), mu());
        }

        auto eccentricity_vector() const
        {
            return math::orbit::eccentricity_vector(position(), velocity(), mu());
        }

        real eccentricity() const
        {
            return orbit::checked_eccentricity(eccentricity_vector());
        }

        real longitude() const
        {
            return orbit::node_longitude(orbit::reference_axis(normal()));
        }

        real periapsis() const
        {
            const auto n = normal();
            const auto e = eccentricity_vector();
            if (numeric::zero(orbit::checked_eccentricity(e)))
                return real{0};
            const auto axis = orbit::reference_axis(n);
            return numeric::wrap_angle(orbit::oriented_angle(axis, e, n));
        }

        real anomaly() const
        {
            const auto n = normal();
            auto axis = eccentricity_vector();
            if (numeric::zero(orbit::checked_eccentricity(axis)))
                axis = orbit::reference_axis(n);
            const real angle = orbit::oriented_angle(axis, position(), n);
            return numeric::less_than(energy(), real{0}) ? numeric::wrap_angle(angle) : angle;
        }
    };

    /** Resolve the two slots once, even for reordered selections from a larger run. */
    template<math::floating_point real>
    class recorded_pair
    {
        using access = nbody::detail::trajectory_access;
        const nbody::trajectory<real>& history_;
        std::size_t first_, second_;
        std::optional<real> mu_;

        public:
            recorded_pair(const nbody::trajectory<real>& history, particle::particle_id reference,
                          particle::particle_id target)
                : history_(history), first_(access::slot_for(history, reference)),
                  second_(access::slot_for(history, target))
            {
                if (first_ == second_)
                    throw std::invalid_argument("Orbital measurements require distinct particles");
                const auto& run = history.metadata();
                if (!run || !run->settings)
                    return;

                const auto& bodies = run->settings->particles;
                if (bodies.size() != history.particle_count() ||
                    bodies[first_].id != reference || bodies[second_].id != target)
                    return;
                mu_ = math::grav::gravitational_parameter(
                    bodies[first_].mass, bodies[second_].mass, run->settings->gravity.G);
            }

            pair_view<real> at(std::size_t index) const
            {
                const auto [time, pos, vel] = history_.frame(index);
                return {time, pos, vel, first_, second_, mu_};
            }
    };

    template<typename Evaluate>
    template<math::floating_point real, typename Solver>
    auto orbital_function<Evaluate>::operator()(const nbody::simulation<real, Solver>& sim,
        particle::particle_id reference, particle::particle_id target) const
    {
        const auto& bodies = sim.system().particles();
        const auto first = bodies.slot_for(reference);
        const auto second = bodies.slot_for(target);
        if (first == second)
            throw std::invalid_argument("Orbital measurements require distinct particles");
        const auto [time, masses, pos, vel, config] = sample(sim);
        const auto mu = math::grav::gravitational_parameter(masses[first], masses[second], config.G);
        return evaluate(pair_view<real>{time, pos, vel, first, second, mu});
    }

    template<typename Evaluate>
    template<math::floating_point real>
    auto orbital_function<Evaluate>::operator()(const nbody::trajectory<real>& history,
        std::size_t index, particle::particle_id reference, particle::particle_id target) const
    {
        return evaluate(recorded_pair(history, reference, target).at(index));
    }

    template<typename Evaluate>
    template<math::floating_point real>
    auto orbital_function<Evaluate>::operator()(const nbody::trajectory<real>& history,
        particle::particle_id reference, particle::particle_id target) const
    {
        return make_series<recorded_pair<real>>(history, evaluate, reference, target);
    }
}
