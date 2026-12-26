#pragma once

#include "time_series.h"
#include "math/grav.h"
#include "math/mechanics.h"
#include "simulation/simulation.h"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace astro::analysis
{
    /** Snapshot of an isolated system. Angular momentum is about the center of mass. */
    template<math::floating_point real>
    struct measurements
    {
        real time, kinetic, potential;
        vec3<real> momentum, angular_momentum, center, center_velocity;

        [[nodiscard]] constexpr real energy() const
        {
            return math::mech::total_energy(kinetic, potential);
        }
    };

    namespace detail
    {
        /** Each built-in quantity accepts a simulation, one frame or a full trajectory. */
        template<typename Evaluate>
        struct measurement_function
        {
            Evaluate evaluate;

            template<math::floating_point real, typename Solver>
            [[nodiscard]] auto operator()(const nbody::simulation<real, Solver>& sim) const;

            template<math::floating_point real>
            [[nodiscard]] auto operator()(const nbody::trajectory<real>& history,
                                          std::size_t index) const;

            template<math::floating_point real>
            [[nodiscard]] auto operator()(const nbody::trajectory<real>& history) const;
        };
    }
    inline constexpr detail::measurement_function kinetic_energy{
        [](const auto& frame) { return frame.kinetic_energy(); }};
    inline constexpr detail::measurement_function potential_energy{
        [](const auto& frame) { return frame.potential_energy(); }};
    inline constexpr detail::measurement_function total_energy{
        [](const auto& frame) { return frame.total_energy(); }};
    inline constexpr detail::measurement_function linear_momentum{
        [](const auto& frame) { return frame.linear_momentum(); }};
    inline constexpr detail::measurement_function angular_momentum{
        [](const auto& frame) { return frame.angular_momentum(); }};
    inline constexpr detail::measurement_function center_of_mass{
        [](const auto& frame) { return frame.center_of_mass(); }};
    inline constexpr detail::measurement_function center_of_mass_velocity{
        [](const auto& frame) { return frame.center_of_mass_velocity(); }};
}

#include "measurements.tpp"
