#pragma once

#include "measurements.h"
#include "math/orbit.h"

namespace astro::analysis
{
    namespace detail
    {
        /** All relative vectors point from the reference particle to the target. */
        template<typename Evaluate>
        struct orbital_function
        {
            Evaluate evaluate;

            template<math::floating_point real, typename Solver>
            [[nodiscard]] auto operator()(const nbody::simulation<real, Solver>& sim,
                particle::particle_id reference, particle::particle_id target) const;

            template<math::floating_point real>
            [[nodiscard]] auto operator()(const nbody::trajectory<real>& history, std::size_t index,
                particle::particle_id reference, particle::particle_id target) const;

            template<math::floating_point real>
            [[nodiscard]] auto operator()(const nbody::trajectory<real>& history,
                particle::particle_id reference, particle::particle_id target) const;
        };
    }

    inline constexpr detail::orbital_function relative_position{
        [](const auto& pair) { return pair.position(); }};
    inline constexpr detail::orbital_function relative_velocity{
        [](const auto& pair) { return pair.velocity(); }};
    inline constexpr detail::orbital_function distance{
        [](const auto& pair) { return math::vec::magnitude(pair.position()); }};
    inline constexpr detail::orbital_function relative_speed{
        [](const auto& pair) { return math::vec::magnitude(pair.velocity()); }};
    inline constexpr detail::orbital_function radial_velocity{
        [](const auto& pair) { return math::orbit::radial_velocity(pair.position(), pair.velocity()); }};

    /** Specific angular momentum is the vector r × v. */
    inline constexpr detail::orbital_function specific_angular_momentum{
        [](const auto& pair) { return pair.angular_momentum(); }};
    inline constexpr detail::orbital_function specific_orbital_energy{
        [](const auto& pair) { return pair.energy(); }};
    inline constexpr detail::orbital_function eccentricity{
        [](const auto& pair) { return pair.eccentricity(); }};
    inline constexpr detail::orbital_function semi_major_axis{
        [](const auto& pair) { return pair.axis(); }};
    /** Each unbound sample has an empty period. */
    inline constexpr detail::orbital_function orbital_period{
        [](const auto& pair) { return pair.period(); }};
    inline constexpr detail::orbital_function inclination{
        [](const auto& pair) { return pair.inclination(); }};
    inline constexpr detail::orbital_function longitude_of_ascending_node{
        [](const auto& pair) { return pair.longitude(); }};
    inline constexpr detail::orbital_function argument_of_periapsis{
        [](const auto& pair) { return pair.periapsis(); }};
    inline constexpr detail::orbital_function true_anomaly{
        [](const auto& pair) { return pair.anomaly(); }};

    /** Recover all instantaneous two-body elements in one pass. */
    inline constexpr detail::orbital_function orbital_elements{
        [](const auto& pair) {
            return math::orbit::cartesian_to_keplerian(pair.position(), pair.velocity(), pair.mu());
        }};
}

#include "orbital.tpp"
