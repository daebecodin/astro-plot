#pragma once

#include "measurements.h"
#include "math/error.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace astro::analysis
{
    /** Drift magnitudes. Relative energy error is undefined when the reference energy is zero. */
    template<math::floating_point real>
    struct conservation_error
    {
        real time, energy_error;
        std::optional<real> relative_energy_error;
        real momentum_drift, angular_momentum_drift, center_of_mass_drift;
    };

    /** Compare R(t) with the inertial trajectory R₀ + V₀(t − t₀). */
    template<math::floating_point real>
    [[nodiscard]] constexpr conservation_error<real> conservation(const measurements<real>& initial,
                                                           const measurements<real>& current)
    {
        using math::error::absolute_error;
        const auto dt = current.time - initial.time;
        const auto& [x, y, z] = initial.center;
        const auto& [vx, vy, vz] = initial.center_velocity;
        const vec3<real> expected{x + dt * vx, y + dt * vy, z + dt * vz};
        std::optional<real> relative;
        if (!numeric::zero(initial.energy()))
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

    /** Use the first saved frame as the reference, which may be later than the run start. */
    template<math::floating_point real>
    [[nodiscard]] std::vector<conservation_error<real>> conservation(
        const nbody::trajectory<real>& history)
    {
        if (!history.frame_count())
            return {};

        const detail::recorded_system system(history);
        const auto initial = system.at(0).measure();
        std::vector<conservation_error<real>> result;
        result.reserve(history.frame_count());
        result.push_back(conservation(initial, initial));
        for (std::size_t i = 1; i < history.frame_count(); ++i)
            result.push_back(conservation(initial, system.at(i).measure()));
        return result;
    }
}
