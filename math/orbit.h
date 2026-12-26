/** @file */
/* Use positions and velocities relative to the primary, μ = G(m₁ + m₂), and angles in radians. */
#pragma once

#include "astro_time.h"
#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace astro::math::orbit
{
    /**
     * Undefined node and periapsis angles default to zero. Measure true anomaly from the
     * remaining reference direction. Only bound orbits have a period.
     */
    template<math::floating_point real, typename Axis = real>
    struct orbital_elements
    {
        Axis semi_major_axis{};
        real eccentricity{};
        real inclination{};
        real longitude_of_ascending_node{};
        real argument_of_periapsis{};
        real true_anomaly{};
        /* Recovered elements remain numeric. Unit-aware inputs also accept durations. */
        using period_type = std::conditional_t<math::floating_point<Axis>, real, time_input>;
        std::optional<period_type> orbital_period{};
    };

    namespace detail
    {
        template<floating_point real>
        constexpr void check_orbital_parameters(real radius, real mu)
        {
            if (!math::physical::valid_orbital_parameters(radius, mu))
                throw std::domain_error(
                    "Orbital radius and gravitational parameter must be finite and positive");
        }

        /** Require finite relative coordinates and positive, finite μ. */
        template<math::floating_point real>
        constexpr bool valid_cartesian_state(const vec3<real>& position, const vec3<real>& velocity,
                                             real mu)
        {
            return numeric::finite(position) && numeric::finite(velocity) &&
                   numeric::positive_finite(mu);
        }

        /** Signed angle about the plane normal, atan2(n · (â × b̂), â · b̂). */
        template<math::floating_point real>
        constexpr real oriented_angle(const vec3<real>& from, const vec3<real>& to,
                                      const vec3<real>& normal)
        {
            vec3<real> a { math::vec::normalize(from) };
            vec3<real> b { math::vec::normalize(to) };
            real sine { math::vec::dot(normal, math::vec::cross(a, b)) };
            real cosine { math::vec::dot(a, b) };
            return std::atan2(sine, cosine);
        }

        /** A finite semimajor axis requires positive μ and nonzero specific energy. */
        template<math::floating_point real>
        constexpr bool valid_semi_major_axis_inputs(real mu, real energy)
        {
            return numeric::positive_finite(mu) && numeric::finite(energy) &&
                numeric::nonzero(energy);
        }

        /** Elliptic orbit with finite anomaly and 0 ≤ e < 1. */
        template<math::floating_point real>
        constexpr bool valid_elliptic_anomaly(real anomaly, real e)
        {
            return numeric::in_half_open_range(e, real{0}, real{1}) &&
                numeric::finite(anomaly);
        }

        /** Require finite a and finite, nonnegative e before computing distances. */
        template<math::floating_point real>
        constexpr bool valid_conic_inputs(real a, real e)
        {
            return numeric::finite(a) && numeric::nonnegative_finite(e);
        }

        /** Require positive p, nonnegative e and finite true anomaly. */
        template<math::floating_point real>
        constexpr bool valid_orbital_radius_inputs(real p, real e, real true_anomaly)
        {
            return numeric::positive_finite(p) && numeric::nonnegative_finite(e) &&
                numeric::finite(true_anomaly);
        }

        /** Validate the conic, radius and gravity before computing velocity. */
        template<math::floating_point real>
        constexpr bool valid_perifocal_state_inputs(real p, real radius, real e, real true_anomaly,
                                                    real mu)
        {
            return valid_orbital_radius_inputs(p, e, true_anomaly) &&
                math::physical::valid_orbital_parameters(radius, mu);
        }

        /** Inclination must be in [0, π]. Both other angles must be finite. */
        template<math::floating_point real>
        constexpr bool valid_perifocal_basis_inputs(real inclination, real ascending_node,
                                                    real periapsis)
        {
            return numeric::in_closed_range(inclination, real{0}, std::numbers::pi_v<real>) &&
                numeric::finite(ascending_node) && numeric::finite(periapsis);
        }
    }

    /** Outward radial speed, vᵣ = (r · v) / |r|. Requires nonzero separation. */
    template<math::floating_point real>
    constexpr real radial_velocity(real rx, real ry, real rz, real vx, real vy, real vz)
    {
        real radius { math::vec::magnitude(rx, ry, rz) };
        if (!numeric::positive_finite(radius))
            throw std::domain_error("Orbital radius must be finite and positive");

        real dot_prod { math::vec::dot(rx, ry, rz, vx, vy, vz) };
        return dot_prod / radius;
    }

    /** Eccentricity vector, e = v × (r × v) / μ − r / |r|. */
    template<math::floating_point real>
    constexpr vec3<real> eccentricity_vector(real rx, real ry, real rz,
            real vx, real vy, real vz, real mu)
    {
        real radius { math::vec::magnitude(rx, ry, rz) };
        detail::check_orbital_parameters(radius, mu);

        auto [hx, hy, hz] = math::vec::cross(rx, ry, rz, vx, vy, vz);
        auto [cx, cy, cz] = math::vec::cross(vx, vy, vz, hx, hy, hz);

        return {cx / mu - rx / radius,
            cy / mu - ry / radius,
            cz / mu - rz / radius};
    }

    /** Scalar eccentricity is the length of the eccentricity vector. */
    template<math::floating_point real>
    constexpr real eccentricity(real ex, real ey, real ez)
    {
        return math::vec::magnitude(ex, ey, ez);
    }

    /** Specific orbital energy, ε = |v|² / 2 − μ / |r|. */
    template<math::floating_point real>
    constexpr real specific_orbital_energy(real rx, real ry, real rz,
            real vx, real vy, real vz, real mu)
    {
        real radius { math::vec::magnitude(rx, ry, rz) };
        detail::check_orbital_parameters(radius, mu);

        real speed_squared { math::vec::squared_magnitude(vx, vy, vz) };
        return speed_squared / real{2} - mu / radius;
    }

    /** Signed semimajor axis, a = −μ / (2ε). Parabolic energy is excluded. */
    template<math::floating_point real>
    constexpr real semi_major_axis(real mu, real energy)
    {
        if (!detail::valid_semi_major_axis_inputs(mu, energy))
            throw std::domain_error(
                "Semi-major axis requires positive gravity and finite, nonzero energy");

        return -(mu / real{2}) / energy;
    }

    /** Closest distance q = a(1 − e). Hyperbolic orbits use negative a. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real periapsis_distance(real a, real e)
    {
        if (!detail::valid_conic_inputs(a, e))
            throw std::domain_error("Invalid semi-major axis or eccentricity");

        const real q = a * (real{1} - e);
        if (!numeric::positive_finite(q))
            throw std::domain_error("Periapsis requires a consistent elliptical or hyperbolic orbit");
        return q;
    }

    /** Farthest distance Q = a(1 + e) exists only for a bound ellipse. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real apoapsis_distance(real a, real e)
    {
        if (!numeric::positive_finite(a) || !numeric::in_half_open_range(e, real{0}, real{1}))
            throw std::domain_error("Apoapsis requires a bound elliptical orbit");

        const real Q = a * (real{1} + e);
        if (!numeric::finite(Q))
            throw std::overflow_error("Apoapsis exceeds simulation precision");
        return Q;
    }

    /** Approximate Hill radius a ∛(m / 3M) for a nearly circular orbit with m ≪ M. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real hill_radius(real a, real mass, real primary_mass)
    {
        if (!numeric::all_positive_finite(a, primary_mass) || !physical::valid_mass(mass))
            throw std::domain_error("Invalid orbital size or masses for Hill radius");

        const real ratio = std::cbrt(mass) / std::cbrt(primary_mass);
        return a * (ratio / std::cbrt(real{3}));
    }

    /** Bound orbit period, T = 2π√(a³ / μ) for positive a and μ. */
    template<math::floating_point real>
    constexpr real orbital_period(real a, real mu)
    {
        if (!numeric::all_positive_finite(a, mu))
            throw std::domain_error(
                "Orbital period requires a finite, positive semi-major axis and gravity");

        return real{2} * std::numbers::pi_v<real> * a * std::sqrt(a / mu);
    }

    /** a = ∛(μ(T / 2π)²). Take cube roots first to avoid overflowing μT². */
    template<math::floating_point real>
    [[nodiscard]] constexpr real semi_major_axis_from_period(real period, real mu)
    {
        if (!numeric::all_positive_finite(period, mu))
            throw std::domain_error("Period and gravitational parameter must be finite and positive");

        const real scale = std::cbrt(period) / std::cbrt(real{2} * std::numbers::pi_v<real>);
        const real axis = std::cbrt(mu) * scale * scale;
        if (!numeric::positive_finite(axis))
            throw std::overflow_error("Derived semi-major axis exceeds simulation precision");
        return axis;
    }

    /** Elliptic mean anomaly, M = E − e sin E for 0 ≤ e < 1. */
    template<math::floating_point real>
    constexpr real kepler_equation(real eccentric_anomaly, real e)
    {
        if (!detail::valid_elliptic_anomaly(eccentric_anomaly, e))
            throw std::domain_error(
                "Kepler's equation requires an elliptical orbit and a finite anomaly");

        return eccentric_anomaly - e * std::sin(eccentric_anomaly);
    }

    /** Elliptic E from true anomaly ν using tan(E/2) = √((1−e)/(1+e)) tan(ν/2). */
    template<math::floating_point real>
    [[nodiscard]] constexpr real eccentric_anomaly(real true_anomaly, real e)
    {
        if (!detail::valid_elliptic_anomaly(true_anomaly, e))
            throw std::domain_error("Eccentric anomaly requires an ellipse and finite true anomaly");

        const real half = true_anomaly / real{2};
        const real y = std::sqrt(real{1} - e) * std::sin(half);
        const real x = std::sqrt(real{1} + e) * std::cos(half);
        return numeric::wrap_angle(real{2} * std::atan2(y, x));
    }

    /** Elliptic M from true anomaly ν in radians, wrapped to [0, 2π). */
    template<math::floating_point real>
    [[nodiscard]] constexpr real mean_anomaly(real true_anomaly, real e)
    {
        return numeric::wrap_angle(kepler_equation(eccentric_anomaly(true_anomaly, e), e));
    }

    /** Semi-latus rectum, p = a(1 − e²) for an ellipse or hyperbola. */
    template<math::floating_point real>
    constexpr real semi_latus_rectum(real a, real e)
    {
        if (!detail::valid_conic_inputs(a, e))
            throw std::domain_error("Invalid semi-major axis or eccentricity");

        real p { a * (real{1} - e) * (real{1} + e) };
        if (!numeric::positive_finite(p))
            throw std::domain_error("Elements must describe an elliptical or hyperbolic orbit");

        return p;
    }

    /** Radius at true anomaly ν, r = p / (1 + e cos ν). The denominator must be positive. */
    template<math::floating_point real>
    constexpr real orbital_radius(real p, real e, real true_anomaly)
    {
        if (!detail::valid_orbital_radius_inputs(p, e, true_anomaly))
            throw std::domain_error("Invalid orbital geometry or anomaly");

        real denominator { real{1} + e * std::cos(true_anomaly) };
        if (!numeric::positive(denominator))
            throw std::domain_error("True anomaly must correspond to a physical orbital radius");

        return p / denominator;
    }

    /**
     * Return position r(cos ν, sin ν) and velocity √(μ/p)(−sin ν, e + cos ν) in the orbital plane.
     */
    template<math::floating_point real>
    constexpr std::pair<vec2<real>, vec2<real>> perifocal_state(
            real p, real radius, real e, real true_anomaly, real mu)
    {
        if (!detail::valid_perifocal_state_inputs(p, radius, e, true_anomaly, mu))
            throw std::domain_error("Invalid perifocal state parameters");

        real cos_anomaly { std::cos(true_anomaly) };
        real sin_anomaly { std::sin(true_anomaly) };
        real speed_scale { std::sqrt(mu / p) };

        vec2<real> position {radius * cos_anomaly, radius * sin_anomaly};
        vec2<real> velocity {-speed_scale * sin_anomaly, speed_scale * (e + cos_anomaly)};

        return {position, velocity};
    }

    namespace detail
    {
        template<math::floating_point real>
        constexpr vec3<real> perifocal_axis(real cos_node, real sin_node, real cos_inc,
                                            real sin_inc, real cos_peri, real sin_peri)
        {
            return {cos_node * cos_peri - sin_node * sin_peri * cos_inc,
                    sin_node * cos_peri + cos_node * sin_peri * cos_inc,
                    sin_peri * sin_inc};
        }

        template<math::floating_point real>
        constexpr std::pair<real, real> cosine_sine(real angle)
        {
            return {std::cos(angle), std::sin(angle)};
        }
    }
    /** The first two columns of Rz(Ω) Rx(i) Rz(ω) give the periapsis and transverse axes. */
    template<math::floating_point real>
    constexpr std::pair<vec3<real>, vec3<real>> perifocal_basis(
            real inclination, real ascending_node, real periapsis)
    {
        if (!detail::valid_perifocal_basis_inputs(inclination, ascending_node, periapsis))
            throw std::domain_error("Invalid orbital orientation angles");

        const auto [cn, sn] = detail::cosine_sine(ascending_node);
        const auto [ci, si] = detail::cosine_sine(inclination);
        const auto [cp, sp] = detail::cosine_sine(periapsis);
        return {detail::perifocal_axis(cn, sn, ci, si, cp, sp),
                detail::perifocal_axis(cn, sn, ci, si, -sp, cp)};
    }

    /** Map (x, y) to x p̂ + y q̂ in the Cartesian frame. */
    template<math::floating_point real>
    constexpr vec3<real> perifocal_to_cartesian(const vec2<real>& vector,
            const vec3<real>& p_axis, const vec3<real>& q_axis)
    {
        const auto& [x, y] = vector;
        const auto& [px, py, pz] = p_axis;
        const auto& [qx, qy, qz] = q_axis;
        return {x * px + y * qx,
            x * py + y * qy,
            x * pz + y * qz};
    }

    /**
     * Return relative position and velocity for an ellipse or hyperbola.
     * Rotate both perifocal vectors by the same Rz(Ω) Rx(i) Rz(ω) basis.
     */
    template<math::floating_point real>
    constexpr std::pair<vec3<real>, vec3<real>> keplerian_to_cartesian(
            real a, real e, real inclination, real ascending_node,
            real periapsis, real true_anomaly, real mu)
    {
        /* 1. Compute the semi-latus rectum. */
        real p { semi_latus_rectum(a, e) };

        /* 2. Compute the orbital radius. */
        real radius { orbital_radius(p, e, true_anomaly) };

        /* 3. Calculate position and velocity in the perifocal plane. */
        auto [position_pf, velocity_pf] = perifocal_state(p, radius, e, true_anomaly, mu);

        /* 4. Determine the orientation of the orbital plane. */
        auto [p_axis, q_axis] = perifocal_basis(inclination, ascending_node, periapsis);

        /* 5. Transform both perifocal vectors into Cartesian coordinates. */
        vec3<real> position { perifocal_to_cartesian(position_pf, p_axis, q_axis) };
        vec3<real> velocity { perifocal_to_cartesian(velocity_pf, p_axis, q_axis) };
        return {position, velocity};
    }

    /** Planar radial speed, positive outward. */
    template<math::floating_point real>
    constexpr real radial_velocity(const vec2<real>& position, const vec2<real>& velocity)
    {
        const auto& [rx, ry] = position;
        const auto& [vx, vy] = velocity;
        return radial_velocity(rx, ry, real{0}, vx, vy, real{0});
    }

    /** Spatial radial speed, positive outward. */
    template<math::floating_point real>
    constexpr real radial_velocity(const vec3<real>& position, const vec3<real>& velocity)
    {
        const auto& [rx, ry, rz] = position;
        const auto& [vx, vy, vz] = velocity;
        return radial_velocity(rx, ry, rz, vx, vy, vz);
    }

    /** Planar eccentricity vector pointing toward periapsis when e > 0. */
    template<math::floating_point real>
    constexpr vec2<real> eccentricity_vector(const vec2<real>& position, const vec2<real>& velocity,
                                             real mu)
    {
        const auto& [rx, ry] = position;
        const auto& [vx, vy] = velocity;
        const auto [ex, ey, ez] = eccentricity_vector(rx, ry, real{0}, vx, vy, real{0}, mu);
        return {ex, ey};
    }

    /** Spatial eccentricity vector pointing toward periapsis when e > 0. */
    template<math::floating_point real>
    constexpr vec3<real> eccentricity_vector(const vec3<real>& position, const vec3<real>& velocity,
                                             real mu)
    {
        const auto& [rx, ry, rz] = position;
        const auto& [vx, vy, vz] = velocity;
        return eccentricity_vector(rx, ry, rz, vx, vy, vz, mu);
    }

    /** Length of the planar eccentricity vector. */
    template<math::floating_point real>
    constexpr real eccentricity(const vec2<real>& e)
    {
        const auto& [ex, ey] = e;
        return eccentricity(ex, ey, real{0});
    }

    /** Length of the spatial eccentricity vector. */
    template<math::floating_point real>
    constexpr real eccentricity(const vec3<real>& e)
    {
        const auto& [ex, ey, ez] = e;
        return eccentricity(ex, ey, ez);
    }

    /** Specific energy of the planar relative state. */
    template<math::floating_point real>
    constexpr real specific_orbital_energy(const vec2<real>& position, const vec2<real>& velocity,
                                           real mu)
    {
        const auto& [rx, ry] = position;
        const auto& [vx, vy] = velocity;
        return specific_orbital_energy(rx, ry, real{0}, vx, vy, real{0}, mu);
    }

    /** Specific energy of the spatial relative state. */
    template<math::floating_point real>
    constexpr real specific_orbital_energy(const vec3<real>& position, const vec3<real>& velocity,
                                           real mu)
    {
        const auto& [rx, ry, rz] = position;
        const auto& [vx, vy, vz] = velocity;
        return specific_orbital_energy(rx, ry, rz, vx, vy, vz, mu);
    }

    /** Rotate position and velocity by the periapsis angle measured from +x. */
    template<math::floating_point real>
    constexpr std::pair<vec2<real>, vec2<real>> keplerian_to_cartesian(
            real a, real e, real periapsis, real true_anomaly, real mu)
    {
        auto [position, velocity] =
            keplerian_to_cartesian(a, e, real{0}, real{0}, periapsis, true_anomaly, mu);
        const auto& [rx, ry, rz] = position;
        const auto& [vx, vy, vz] = velocity;
        return {vec2<real>{rx, ry}, vec2<real>{vx, vy}};
    }

    namespace detail
    {
        template<math::floating_point real>
        constexpr vec3<real> orbital_normal(const vec3<real>& position, const vec3<real>& velocity)
        {
            const auto h = math::vec::cross(position, velocity);
            real h_magnitude { math::vec::magnitude(h) };
            if (!numeric::positive_finite(h_magnitude))
                throw std::domain_error(
                    "Orbital elements require nonzero, finite angular momentum");
            return math::vec::normalize(h);
        }

        template<math::floating_point real>
        inline constexpr real angle_tolerance = real{32} * std::numeric_limits<real>::epsilon();

        /** Treat roundoff near a circle as zero so all angle measurements agree. */
        template<math::floating_point real>
        constexpr real checked_eccentricity(const vec3<real>& vector)
        {
            const real e = eccentricity(vector);
            if (!numeric::finite(e))
                throw std::domain_error("Orbital eccentricity must be finite");
            return numeric::greater_than(e, angle_tolerance<real>) ? e : real{0};
        }

        /** Near the equatorial plane the node direction is unreliable. Use +x instead. */
        template<math::floating_point real>
        constexpr vec3<real> reference_axis(const vec3<real>& normal)
        {
            const vec3<real> node{-normal.y, normal.x, real{0}};
            if (!numeric::greater_than(vec::magnitude(node), angle_tolerance<real>))
                return {real{1}, real{0}, real{0}};
            return node;
        }

        template<math::floating_point real>
        constexpr real inclination(const vec3<real>& normal)
        {
            return std::atan2(vec::magnitude(normal.x, normal.y), normal.z);
        }

        template<math::floating_point real>
        constexpr real node_longitude(const vec3<real>& axis)
        {
            return numeric::wrap_angle(std::atan2(axis.y, axis.x));
        }

        template<math::floating_point real>
        constexpr void set_angles(orbital_elements<real>& elements, const vec3<real>& normal,
                                  const vec3<real>& position, const vec3<real>& e_vector)
        {
            const auto axis = reference_axis(normal);
            elements.inclination = inclination(normal);
            elements.longitude_of_ascending_node = node_longitude(axis);
            /* A circular orbit has no unique periapsis. Measure phase from the reference axis. */
            const bool circular = numeric::zero(elements.eccentricity);
            if (!circular)
                elements.argument_of_periapsis =
                    numeric::wrap_angle(oriented_angle(axis, e_vector, normal));
            elements.true_anomaly = oriented_angle(circular ? axis : e_vector, position, normal);
        }

        template<math::floating_point real>
        constexpr void set_orbit_size(orbital_elements<real>& elements, real energy, real mu)
        {
            elements.semi_major_axis = std::numeric_limits<real>::infinity();
            if (numeric::nonzero(energy))
                elements.semi_major_axis = semi_major_axis(mu, energy);
            else
                elements.eccentricity = real{1};
            if (numeric::less_than(energy, real{0}))
            {
                elements.orbital_period = orbital_period(elements.semi_major_axis, mu);
                elements.true_anomaly = numeric::wrap_angle(elements.true_anomaly);
            }
        }
    }
    /**
     * Recover elements from h = r × v and the eccentricity vector. Parabolic orbits have infinite
     * a.
     * Undefined angles default to zero. True anomaly is in [0, 2π) for bound orbits and signed
     * otherwise.
     */
    template<math::floating_point real>
    constexpr orbital_elements<real> cartesian_to_keplerian(const vec3<real>& position,
                                                          const vec3<real>& velocity, real mu)
    {
        if (!detail::valid_cartesian_state(position, velocity, mu))
            throw std::domain_error("Invalid relative Cartesian state");
        const auto normal = detail::orbital_normal(position, velocity);
        const auto e_vector = eccentricity_vector(position, velocity, mu);
        orbital_elements<real> elements{};
        const real energy = specific_orbital_energy(position, velocity, mu);
        elements.eccentricity = detail::checked_eccentricity(e_vector);
        detail::set_angles(elements, normal, position, e_vector);
        detail::set_orbit_size(elements, energy, mu);
        return elements;
    }

    /** Treat the xy-plane as the orbital plane. */
    template<math::floating_point real>
    constexpr orbital_elements<real> cartesian_to_keplerian(const vec2<real>& position,
                                                          const vec2<real>& velocity, real mu)
    {
        const auto& [rx, ry] = position;
        const auto& [vx, vy] = velocity;
        return cartesian_to_keplerian(vec3<real>{rx, ry, real{0}},
                                      vec3<real>{vx, vy, real{0}}, mu);
    }

    /** Convert relative Cartesian components to orbital elements. */
    template<math::floating_point real>
    constexpr orbital_elements<real> cartesian_to_keplerian(real rx, real ry, real rz,
                                                          real vx, real vy, real vz, real mu)
    {
        return cartesian_to_keplerian(vec3<real>{rx, ry, rz}, vec3<real>{vx, vy, vz}, mu);
    }

    /** Use zero z position and velocity for a planar orbit. */
    template<math::floating_point real>
    constexpr orbital_elements<real> cartesian_to_keplerian(real rx, real ry, real vx, real vy,
                                                            real mu)
    {
        return cartesian_to_keplerian(vec2<real>{rx, ry}, vec2<real>{vx, vy}, mu);
    }
}
