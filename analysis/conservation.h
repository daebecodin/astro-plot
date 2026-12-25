#pragma once

#include "math/error.h"
#include "math/grav.h"
#include "math/mechanics.h"
#include "simulation/simulation.h"

#include <algorithm>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace analysis
{
    /** Snapshot of an isolated system. Angular momentum is about the center of mass. */
    template<math::Real real>
    struct Measurements
    {
        real time, kinetic, potential;
        Vec3<real> momentum, angular_momentum, center, center_velocity;

        [[nodiscard]] constexpr real energy() const
        {
            return math::mech::total_energy(kinetic, potential);
        }
    };

    /** Exact potential energy costs O(N²), including for Barnes–Hut trajectories. */
    template<math::Real real, typename Field>
        requires (std::same_as<Field, Vec3SoA<real>> || std::same_as<Field, Vec3SoAView<real>>)
    [[nodiscard]] constexpr Measurements<real> measure(
        real time, std::span<const std::type_identity_t<real>> masses,
        const Field& positions, const Field& velocities, const nbody::SystemConfig<real>& config)
    {
        using namespace math::mech;
        return {
            .time = time,
            .kinetic = kinetic_energy(masses, velocities),
            .potential = math::grav::gravitational_potential_energy(
                masses, positions, config.softening, config.G),
            .momentum = linear_momentum(masses, velocities),
            .angular_momentum = angular_momentum(masses, positions, velocities),
            .center = center_of_mass(masses, positions),
            .center_velocity = center_of_mass_velocity(masses, velocities)};
    }

    template<math::Real real, typename Solver>
    [[nodiscard]] Measurements<real> measure(const nbody::Simulation<real, Solver>& sim)
    {
        const auto& system = sim.system();
        const auto& state = sim.state();
        return measure(sim.time(), system.particles().masses(), state.pos, state.vel,
                       system.config());
    }

    /** Drift magnitudes. Relative energy error is undefined when the reference energy is zero. */
    template<math::Real real>
    struct Conservation
    {
        real time, energy_error;
        std::optional<real> relative_energy_error;
        real momentum_drift, angular_momentum_drift, center_of_mass_drift;
    };

    /** Compare R(t) with the inertial trajectory R₀ + V₀(t − t₀). */
    template<math::Real real>
    [[nodiscard]] constexpr Conservation<real> conservation(const Measurements<real>& initial,
                                                           const Measurements<real>& current)
    {
        using math::error::absolute_error;
        const auto dt = current.time - initial.time;
        const auto& [x, y, z] = initial.center;
        const auto& [vx, vy, vz] = initial.center_velocity;
        const Vec3<real> expected{x + dt * vx, y + dt * vy, z + dt * vz};
        std::optional<real> relative;
        if (!math::numeric::zero(initial.energy()))
            relative = math::error::relative_error(current.energy(), initial.energy());

        return {
            .time = current.time,
            .energy_error = absolute_error(current.energy(), initial.energy()),
            .relative_energy_error = relative,
            .momentum_drift = absolute_error(current.momentum, initial.momentum),
            .angular_momentum_drift = absolute_error(current.angular_momentum,
                                                      initial.angular_momentum),
            .center_of_mass_drift = absolute_error(current.center, expected)};
    }

    namespace detail
    {
        /** Extract masses once in recorded column order, even for a reordered full selection. */
        template<math::Real real>
        class RecordedSystem
        {
            const nbody::Trajectory<real>& history_;
            std::vector<real> masses_;

            public:
                explicit RecordedSystem(const nbody::Trajectory<real>& history) : history_(history)
                {
                    const auto& run = history.metadata();
                    if (!run || !run->settings || !history.has_velocities())
                        throw std::invalid_argument("Missing run metadata or velocities");
                    const auto& settings = *run->settings;
                    const auto id = &nbody::RecordedParticle<real>::id;
                    const bool complete = settings.system_size == history.particle_count() &&
                        std::ranges::equal(settings.particles, history.ids(), {}, id);
                    if (!complete)
                        throw std::invalid_argument("Conservation requires the full system");

                    masses_.reserve(settings.system_size);
                    for (const auto& particle : settings.particles)
                        masses_.push_back(particle.mass);
                }

                Measurements<real> at(std::size_t index) const
                {
                    const auto frame = history_.frame(index);
                    return measure(frame.time, masses_, frame.positions, *frame.velocities,
                                   history_.metadata()->settings->gravity);
                }
        };
    }

    template<math::Real real>
    [[nodiscard]] Measurements<real> measure(const nbody::Trajectory<real>& history,
                                             std::size_t index)
    {
        return detail::RecordedSystem(history).at(index);
    }

    /** Use the first saved frame as the reference, which may be later than the run start. */
    template<math::Real real>
    [[nodiscard]] std::vector<Conservation<real>> conservation(
        const nbody::Trajectory<real>& history)
    {
        if (!history.frame_count())
            return {};

        const detail::RecordedSystem system(history);
        const auto initial = system.at(0);
        std::vector<Conservation<real>> result;
        result.reserve(history.frame_count());
        result.push_back(conservation(initial, initial));
        for (std::size_t i = 1; i < history.frame_count(); ++i)
            result.push_back(conservation(initial, system.at(i)));
        return result;
    }
}
