/**
 * @file orbit.h
 * @brief Keplerian two-body orbital mechanics.
 * Positions and velocities are relative to the primary body.
 * The gravitational parameter is \f$\mu = G(m_i + m_j)\f$.
 * All angles are in radians.
 */
#pragma once

#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>

namespace math::orbit
{
    /**
     * @brief Classical orbital elements derived from a relative Cartesian state.
     * @details The angles are in radians. Ascending node and argument of
     * periapsis use zero when the corresponding direction is undefined.
     * The true anomaly then represents the angle from the remaining reference
     * direction. Bound orbits have a period and unbound orbits have no period.
     */
    template<typename real>
        requires math::Real<real>
    struct OrbitalElements
    {
        real semi_major_axis;
        real eccentricity;
        real inclination;
        real longitude_of_ascending_node;
        real argument_of_periapsis;
        real true_anomaly;
        std::optional<real> orbital_period;
    };

    namespace detail
    {
        template<Real real>
        constexpr void check_orbital_parameters(real radius, real mu)
        {
            if (!math::physical::valid_orbital_parameters(radius, mu))
                throw std::domain_error("Orbital radius and gravitational parameter must be finite and positive");
        }

        /** @brief Check that a relative Cartesian state and gravitational parameter are finite. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_cartesian_state(const Vec3<real>& position, const Vec3<real>& velocity, real mu)
            {
                return math::numeric::finite(position) && math::numeric::finite(velocity) &&
                       math::numeric::positive_finite(mu);
            }

        /**
         * @brief Compute the signed angle between vectors in an oriented plane.
         * @param normal Unit vector normal to the plane.
         * \f[ \theta=\operatorname{atan2}(\hat{\mathbf{h}}\cdot(\hat{\mathbf{a}}\times\hat{\mathbf{b}}),\hat{\mathbf{a}}\cdot\hat{\mathbf{b}}) \f]
         */
        template<typename real>
            requires math::Real<real>
            constexpr real oriented_angle(const Vec3<real>& from, const Vec3<real>& to, const Vec3<real>& normal)
            {
                Vec3<real> a { math::vec::normalize(from) };
                Vec3<real> b { math::vec::normalize(to) };
                real sine { math::vec::dot(normal, math::vec::cross(a, b)) };
                real cosine { math::vec::dot(a, b) };
                return std::atan2(sine, cosine);
            }

        /** @brief Validate gravity and specific energy for the semi-major axis. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_semi_major_axis_inputs(real mu, real energy)
            {
                return math::numeric::positive_finite(mu) && math::numeric::finite(energy) &&
                    math::numeric::nonzero(energy);
            }

        /** @brief Validate eccentric anomaly and elliptical eccentricity. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_kepler_equation_inputs(real eccentric_anomaly, real e)
            {
                return math::numeric::in_half_open_range(e, real{0}, real{1}) &&
                    math::numeric::finite(eccentric_anomaly);
            }

        /** @brief Validate the semi-major axis and eccentricity before computing the semi-latus rectum. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_semi_latus_rectum_inputs(real a, real e)
            {
                return math::numeric::finite(a) && math::numeric::nonnegative_finite(e);
            }

        /** @brief Validate the orbital geometry and true anomaly. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_orbital_radius_inputs(real p, real e, real true_anomaly)
            {
                return math::numeric::positive_finite(p) && math::numeric::nonnegative_finite(e) &&
                    math::numeric::finite(true_anomaly);
            }

        /** @brief Validate the inputs used to compute a perifocal state. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_perifocal_state_inputs(real p, real radius, real e, real true_anomaly, real mu)
            {
                return valid_orbital_radius_inputs(p, e, true_anomaly) &&
                    math::physical::valid_orbital_parameters(radius, mu);
            }

        /** @brief Validate the orientation of the orbital plane. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_perifocal_basis_inputs(real inclination, real ascending_node, real periapsis)
            {
                return math::numeric::in_closed_range(inclination, real{0}, std::numbers::pi_v<real>) &&
                    math::numeric::finite(ascending_node) && math::numeric::finite(periapsis);
            }
    }

    /**
     * @brief Compute the radial component of relative velocity.
     * @param rx,ry,rz Relative position components.
     * @param vx,vy,vz Relative velocity components.
     * @return Signed radial velocity.
     * @throws std::domain_error If the orbital radius is not finite and positive.
     * \f[ v_r = \frac{\mathbf{r}\cdot\mathbf{v}}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real radial_velocity(real rx, real ry, real rz, real vx, real vy, real vz)
        {
            real radius { math::vec::magnitude(rx, ry, rz) };
            if (!math::numeric::positive_finite(radius))
                throw std::domain_error("Orbital radius must be finite and positive");

            real dot_prod { math::vec::dot(rx, ry, rz, vx, vy, vz) };
            return dot_prod / radius;
        }

    /**
     * @brief Compute the eccentricity vector of a Keplerian orbit.
     * @param rx,ry,rz Relative position components.
     * @param vx,vy,vz Relative velocity components.
     * @param mu Gravitational parameter.
     * @return Eccentricity vector pointing toward periapsis.
     * @throws std::domain_error If the radius or gravitational parameter is invalid.
     * \f[
     * \mathbf{e} = \frac{\mathbf{v}\times(\mathbf{r}\times\mathbf{v})}{\mu}
     * - \frac{\mathbf{r}}{\|\mathbf{r}\|}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> eccentricity_vector(real rx, real ry, real rz,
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

    /**
     * @brief Compute eccentricity from the eccentricity vector.
     * @param ex,ey,ez Eccentricity vector components.
     * @return Scalar eccentricity.
     * \f[ e = \|\mathbf{e}\| = \sqrt{e_x^2+e_y^2+e_z^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real eccentricity(real ex, real ey, real ez)
        {
            return math::vec::magnitude(ex, ey, ez);
        }

    /**
     * @brief Compute the orbital energy per unit reduced mass.
     * @param rx,ry,rz Relative position components.
     * @param vx,vy,vz Relative velocity components.
     * @param mu Gravitational parameter.
     * @return Specific orbital energy.
     * @throws std::domain_error If the radius or gravitational parameter is invalid.
     * \f[ \varepsilon = \frac{\|\mathbf{v}\|^2}{2} - \frac{\mu}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real specific_orbital_energy(real rx, real ry, real rz,
                real vx, real vy, real vz, real mu)
        {
            real radius { math::vec::magnitude(rx, ry, rz) };
            detail::check_orbital_parameters(radius, mu);

            real speed_squared { math::vec::squared_magnitude(vx, vy, vz) };
            return speed_squared / real{2} - mu / radius;
        }

    /**
     * @brief Compute the signed semi-major axis from specific orbital energy.
     * @param mu Gravitational parameter.
     * @param energy Specific orbital energy (nonzero).
     * @return Semi-major axis, positive for elliptical and negative for hyperbolic orbits.
     * @throws std::domain_error If mu is invalid or the energy is zero or non-finite.
     * \f[ a = -\frac{\mu}{2\varepsilon} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real semi_major_axis(real mu, real energy)
        {
            if (!detail::valid_semi_major_axis_inputs(mu, energy))
                throw std::domain_error("Semi-major axis requires positive gravity and finite, nonzero energy");

            return -(mu / real{2}) / energy;
        }

    /**
     * @brief Compute the period of a bound Keplerian orbit.
     * @param a Positive semi-major axis.
     * @param mu Gravitational parameter.
     * @return Orbital period.
     * @throws std::domain_error If a or mu is invalid.
     * \f[ T = 2\pi\sqrt{\frac{a^3}{\mu}} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real orbital_period(real a, real mu)
        {
            if (!math::numeric::all_positive_finite(a, mu))
                throw std::domain_error("Orbital period requires a finite, positive semi-major axis and gravity");

            return real{2} * std::numbers::pi_v<real> * a * std::sqrt(a / mu);
        }

    /**
     * @brief Compute mean anomaly from eccentric anomaly for an elliptical orbit.
     * @param eccentric_anomaly Eccentric anomaly in radians.
     * @param e Orbital eccentricity in [0, 1).
     * @return Mean anomaly in radians.
     * @throws std::domain_error If the eccentricity or anomaly is invalid.
     * \f[ M = E - e\sin E \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real kepler_equation(real eccentric_anomaly, real e)
        {
            if (!detail::valid_kepler_equation_inputs(eccentric_anomaly, e))
                throw std::domain_error("Kepler's equation requires an elliptical orbit and a finite anomaly");

            return eccentric_anomaly - e * std::sin(eccentric_anomaly);
        }

    /**
     * @brief Compute the semi-latus rectum of an elliptical or hyperbolic orbit.
     * @param a Signed semi-major axis.
     * @param e Orbital eccentricity.
     * @return Semi-latus rectum.
     * @throws std::domain_error If the elements do not define a valid conic.
     * \f[ p = a(1-e^2) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real semi_latus_rectum(real a, real e)
        {
            if (!detail::valid_semi_latus_rectum_inputs(a, e))
                throw std::domain_error("Invalid semi-major axis or eccentricity");

            real p { a * (real{1} - e) * (real{1} + e) };
            if (!math::numeric::positive_finite(p))
                throw std::domain_error("Elements must describe an elliptical or hyperbolic orbit");

            return p;
        }

    /**
     * @brief Compute orbital radius at a given true anomaly.
     * @param p Semi-latus rectum.
     * @param e Orbital eccentricity.
     * @param true_anomaly True anomaly in radians.
     * @return Relative orbital radius.
     * @throws std::domain_error If the orbital geometry or anomaly is invalid.
     * \f[ r = \frac{p}{1+e\cos\nu} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real orbital_radius(real p, real e, real true_anomaly)
        {
            if (!detail::valid_orbital_radius_inputs(p, e, true_anomaly))
                throw std::domain_error("Invalid orbital geometry or anomaly");

            real denominator { real{1} + e * std::cos(true_anomaly) };
            if (!math::numeric::positive(denominator))
                throw std::domain_error("True anomaly must correspond to a physical orbital radius");

            return p / denominator;
        }

    /**
     * @brief Compute position and velocity in the two-dimensional perifocal plane.
     * @param p Semi-latus rectum.
     * @param radius Orbital radius.
     * @param e Orbital eccentricity.
     * @param true_anomaly True anomaly in radians.
     * @param mu Gravitational parameter.
     * @return Perifocal position and velocity, in that order.
     * @throws std::domain_error If the orbital geometry or gravitational parameter is invalid.
     * \f[
     * \mathbf{r}_{pf}=r(\cos\nu,\sin\nu), \qquad
     * \mathbf{v}_{pf}=\sqrt{\frac{\mu}{p}}(-\sin\nu,e+\cos\nu)
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr std::pair<Vec2<real>, Vec2<real>> perifocal_state(
                real p, real radius, real e, real true_anomaly, real mu)
        {
            if (!detail::valid_perifocal_state_inputs(p, radius, e, true_anomaly, mu))
                throw std::domain_error("Invalid perifocal state parameters");

            real cos_anomaly { std::cos(true_anomaly) };
            real sin_anomaly { std::sin(true_anomaly) };
            real speed_scale { std::sqrt(mu / p) };

            Vec2<real> position {radius * cos_anomaly, radius * sin_anomaly};
            Vec2<real> velocity {-speed_scale * sin_anomaly, speed_scale * (e + cos_anomaly)};

            return {position, velocity};
        }

    namespace detail
    {
        template<math::Real real>
        constexpr Vec3<real> perifocal_axis(real cos_node, real sin_node, real cos_inc, real sin_inc,
                                             real cos_peri, real sin_peri)
        {
            return {cos_node * cos_peri - sin_node * sin_peri * cos_inc,
                    sin_node * cos_peri + cos_node * sin_peri * cos_inc,
                    sin_peri * sin_inc};
        }

        template<math::Real real>
        constexpr std::pair<real, real> cosine_sine(real angle)
        {
            return {std::cos(angle), std::sin(angle)};
        }
    }
    /**
     * @brief Compute the Cartesian basis vectors of the perifocal plane.
     * @param inclination Inclination i in radians.
     * @param ascending_node Longitude of the ascending node Omega in radians.
     * @param periapsis Argument of periapsis omega in radians.
     * @return Perifocal x-axis and y-axis in Cartesian coordinates.
     * @throws std::domain_error If the orientation angles are invalid.
     * \f[
     * Q = R_z(\Omega)R_x(i)R_z(\omega), \qquad
     * \hat{\mathbf{p}} = Q(1,0,0)^T, \qquad
     * \hat{\mathbf{q}} = Q(0,1,0)^T
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr std::pair<Vec3<real>, Vec3<real>> perifocal_basis(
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

    /**
     * @brief Transform a perifocal vector into Cartesian coordinates.
     * @param vector Two-dimensional perifocal vector.
     * @param p_axis,q_axis Cartesian basis vectors of the perifocal plane.
     * @return Three-dimensional Cartesian vector.
     * \f[ \mathbf{v} = v_{pf,x}\hat{\mathbf{p}} + v_{pf,y}\hat{\mathbf{q}} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> perifocal_to_cartesian(const Vec2<real>& vector,
                const Vec3<real>& p_axis, const Vec3<real>& q_axis)
        {
            const auto& [x, y] = vector;
            const auto& [px, py, pz] = p_axis;
            const auto& [qx, qy, qz] = q_axis;
            return {x * px + y * qx,
                x * py + y * qy,
                x * pz + y * qz};
        }

    /**
     * @brief Convert Keplerian elements into Cartesian position and velocity.
     * @param a Signed semi-major axis.
     * @param e Orbital eccentricity.
     * @param inclination Inclination i in radians.
     * @param ascending_node Longitude of the ascending node Omega in radians.
     * @param periapsis Argument of periapsis omega in radians.
     * @param true_anomaly True anomaly nu in radians.
     * @param mu Gravitational parameter.
     * @return Cartesian position and velocity relative to the primary, in that order.
     * @throws std::domain_error If the elements do not describe a valid elliptical or hyperbolic state.
     * \f[
     * p = a(1-e^2), \qquad r = \frac{p}{1+e\cos\nu}
     * \f]
     * \f[
     * \mathbf{r}_{pf}=r(\cos\nu,\sin\nu,0), \qquad
     * \mathbf{v}_{pf}=\sqrt{\frac{\mu}{p}}(-\sin\nu,e+\cos\nu,0)
     * \f]
     * \f[
     * Q = R_z(\Omega)R_x(i)R_z(\omega), \qquad
     * \mathbf{r}=Q\mathbf{r}_{pf}, \qquad \mathbf{v}=Q\mathbf{v}_{pf}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr std::pair<Vec3<real>, Vec3<real>> keplerian_to_cartesian(
                real a, real e, real inclination, real ascending_node,
                real periapsis, real true_anomaly, real mu)
        {
            // 1. Compute the semi-latus rectum.
            real p { semi_latus_rectum(a, e) };

            // 2. Compute the orbital radius.
            real radius { orbital_radius(p, e, true_anomaly) };

            // 3. Calculate position and velocity in the perifocal plane.
            auto [position_pf, velocity_pf] = perifocal_state(p, radius, e, true_anomaly, mu);

            // 4. Determine the orientation of the orbital plane.
            auto [p_axis, q_axis] = perifocal_basis(inclination, ascending_node, periapsis);

            // 5. Transform both perifocal vectors into Cartesian coordinates.
            Vec3<real> position { perifocal_to_cartesian(position_pf, p_axis, q_axis) };
            Vec3<real> velocity { perifocal_to_cartesian(velocity_pf, p_axis, q_axis) };
            return {position, velocity};
        }

    /** @brief Compute radial velocity from 2D relative position and velocity.
     * \f[ v_r=\frac{\mathbf{r}\cdot\mathbf{v}}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real radial_velocity(const Vec2<real>& position, const Vec2<real>& velocity)
        {
            const auto& [rx, ry] = position;
            const auto& [vx, vy] = velocity;
            return radial_velocity(rx, ry, real{0}, vx, vy, real{0});
        }

    /** @brief Compute radial velocity from 3D relative position and velocity.
     * \f[ v_r=\frac{\mathbf{r}\cdot\mathbf{v}}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real radial_velocity(const Vec3<real>& position, const Vec3<real>& velocity)
        {
            const auto& [rx, ry, rz] = position;
            const auto& [vx, vy, vz] = velocity;
            return radial_velocity(rx, ry, rz, vx, vy, vz);
        }

    /** @brief Compute the eccentricity vector of a planar orbit.
     * \f[ \mathbf{e}=\frac{\mathbf{v}\times(\mathbf{r}\times\mathbf{v})}{\mu}-\frac{\mathbf{r}}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> eccentricity_vector(const Vec2<real>& position, const Vec2<real>& velocity, real mu)
        {
            const auto& [rx, ry] = position;
            const auto& [vx, vy] = velocity;
            const auto [ex, ey, ez] = eccentricity_vector(rx, ry, real{0}, vx, vy, real{0}, mu);
            return {ex, ey};
        }

    /** @brief Compute the eccentricity vector of a 3D orbit.
     * \f[ \mathbf{e}=\frac{\mathbf{v}\times(\mathbf{r}\times\mathbf{v})}{\mu}-\frac{\mathbf{r}}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> eccentricity_vector(const Vec3<real>& position, const Vec3<real>& velocity, real mu)
        {
            const auto& [rx, ry, rz] = position;
            const auto& [vx, vy, vz] = velocity;
            return eccentricity_vector(rx, ry, rz, vx, vy, vz, mu);
        }

    /** @brief Compute scalar eccentricity from a 2D eccentricity vector.
     * \f[ e=\|\mathbf{e}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real eccentricity(const Vec2<real>& e)
        {
            const auto& [ex, ey] = e;
            return eccentricity(ex, ey, real{0});
        }

    /** @brief Compute scalar eccentricity from a 3D eccentricity vector.
     * \f[ e=\|\mathbf{e}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real eccentricity(const Vec3<real>& e)
        {
            const auto& [ex, ey, ez] = e;
            return eccentricity(ex, ey, ez);
        }

    /** @brief Compute specific orbital energy from a 2D relative state.
     * \f[ \varepsilon=\frac{\|\mathbf{v}\|^2}{2}-\frac{\mu}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real specific_orbital_energy(const Vec2<real>& position, const Vec2<real>& velocity, real mu)
        {
            const auto& [rx, ry] = position;
            const auto& [vx, vy] = velocity;
            return specific_orbital_energy(rx, ry, real{0}, vx, vy, real{0}, mu);
        }

    /** @brief Compute specific orbital energy from a 3D relative state.
     * \f[ \varepsilon=\frac{\|\mathbf{v}\|^2}{2}-\frac{\mu}{\|\mathbf{r}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real specific_orbital_energy(const Vec3<real>& position, const Vec3<real>& velocity, real mu)
        {
            const auto& [rx, ry, rz] = position;
            const auto& [vx, vy, vz] = velocity;
            return specific_orbital_energy(rx, ry, rz, vx, vy, vz, mu);
        }

    /**
     * @brief Convert planar Keplerian elements into 2D Cartesian position and velocity.
     * @param a Signed semi-major axis.
     * @param e Orbital eccentricity.
     * @param periapsis Direction of periapsis measured from the positive x-axis in radians.
     * @param true_anomaly True anomaly in radians.
     * @param mu Gravitational parameter.
     * @return Planar position and velocity relative to the primary, in that order.
     * \f[ \mathbf{r}=R(\omega)\mathbf{r}_{pf}, \qquad \mathbf{v}=R(\omega)\mathbf{v}_{pf} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr std::pair<Vec2<real>, Vec2<real>> keplerian_to_cartesian(
                real a, real e, real periapsis, real true_anomaly, real mu)
        {
            auto [position, velocity] = keplerian_to_cartesian(a, e, real{0}, real{0}, periapsis, true_anomaly, mu);
            const auto& [rx, ry, rz] = position;
            const auto& [vx, vy, vz] = velocity;
            return {Vec2<real>{rx, ry}, Vec2<real>{vx, vy}};
        }

    namespace detail
    {
        template<math::Real real>
        constexpr Vec3<real> orbital_normal(const Vec3<real>& position, const Vec3<real>& velocity, real mu)
        {
            if (!detail::valid_cartesian_state(position, velocity, mu))
                throw std::domain_error("Invalid relative Cartesian state");

            Vec3<real> h { math::vec::cross(position, velocity) };
            real h_magnitude { math::vec::magnitude(h) };
            if (!math::numeric::positive_finite(h_magnitude))
                throw std::domain_error("Orbital elements require nonzero, finite angular momentum");
            return math::vec::normalize(h);
        }

        template<math::Real real>
        constexpr real checked_eccentricity(real e, real energy)
        {
            if (!math::numeric::finite(e))
                throw std::domain_error("Orbital eccentricity must be finite");
            if (!math::numeric::finite(energy))
                throw std::domain_error("Specific orbital energy must be finite");
            return e;
        }

        template<math::Real real>
        constexpr Vec3<real> set_reference_axis(OrbitalElements<real>& elements, const Vec3<real>& normal, real tolerance)
        {
            const auto& [nx, ny, nz] = normal;
            Vec3<real> node {-ny, nx, real{0}};
            real node_magnitude { math::vec::magnitude(node) };
            elements.inclination = std::atan2(node_magnitude, nz);
            if (!math::numeric::greater_than(node_magnitude, tolerance))
                return {real{1}, real{0}, real{0}};
            elements.longitude_of_ascending_node = math::numeric::wrap_angle(std::atan2(nx, -ny));
            return node;
        }

        template<math::Real real>
        constexpr void set_angles(OrbitalElements<real>& elements, const Vec3<real>& normal,
                                const Vec3<real>& position, const Vec3<real>& e_vector)
        {
            constexpr real tolerance { real{32} * std::numeric_limits<real>::epsilon() };
            const auto axis = set_reference_axis(elements, normal, tolerance);
            const bool circular = !math::numeric::greater_than(elements.eccentricity, tolerance);
            if (circular)
                elements.eccentricity = real{0};
            else
                elements.argument_of_periapsis = math::numeric::wrap_angle(oriented_angle(axis, e_vector, normal));
            elements.true_anomaly = oriented_angle(circular ? axis : e_vector, position, normal);
        }

        template<math::Real real>
        constexpr void set_orbit_size(OrbitalElements<real>& elements, real energy, real mu)
        {
            elements.semi_major_axis = std::numeric_limits<real>::infinity();
            if (math::numeric::nonzero(energy))
                elements.semi_major_axis = semi_major_axis(mu, energy);
            else
                elements.eccentricity = real{1};
            if (math::numeric::less_than(energy, real{0}))
            {
                elements.orbital_period = orbital_period(elements.semi_major_axis, mu);
                elements.true_anomaly = math::numeric::wrap_angle(elements.true_anomaly);
            }
        }
    }
    /**
     * @brief Convert a 3D relative Cartesian state into classical orbital elements.
     * @param position Relative position vector.
     * @param velocity Relative velocity vector.
     * @param mu Gravitational parameter.
     * @return Orbital elements, with the period present for bound orbits.
     * @throws std::domain_error If the state does not define finite orbital geometry.
     * @details Circular and equatorial orbits use zero for undefined orientation
     * angles. A parabolic orbit has an infinite semi-major axis. True anomaly
     * for bound orbits is wrapped to [0, 2*pi), and for unbound orbits is signed.
     * \f[
     * \mathbf{h}=\mathbf{r}\times\mathbf{v}, \qquad
     * \mathbf{n}=\hat{\mathbf{z}}\times\mathbf{h}, \qquad
     * i=\operatorname{atan2}(\sqrt{h_x^2+h_y^2},h_z), \qquad
     * \Omega=\operatorname{atan2}(n_y,n_x)
     * \f]
     * \f[
     * \omega=\angle_{\mathbf{h}}(\mathbf{n},\mathbf{e}), \qquad
     * \nu=\angle_{\mathbf{h}}(\mathbf{e},\mathbf{r}), \qquad
     * a=-\frac{\mu}{2\varepsilon}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr OrbitalElements<real> cartesian_to_keplerian(const Vec3<real>& position,
                                                              const Vec3<real>& velocity, real mu)
        {
            const auto normal = detail::orbital_normal(position, velocity, mu);
            const auto e_vector = eccentricity_vector(position, velocity, mu);
            OrbitalElements<real> elements{};
            const real energy = specific_orbital_energy(position, velocity, mu);
            elements.eccentricity = detail::checked_eccentricity(eccentricity(e_vector), energy);
            detail::set_angles(elements, normal, position, e_vector);
            detail::set_orbit_size(elements, energy, mu);
            return elements;
        }

    /** @brief Convert a planar relative Cartesian state into orbital elements.
     * The orbital plane is the xy-plane.
     */
    template<typename real>
        requires math::Real<real>
        constexpr OrbitalElements<real> cartesian_to_keplerian(const Vec2<real>& position,
                                                              const Vec2<real>& velocity, real mu)
        {
            const auto& [rx, ry] = position;
            const auto& [vx, vy] = velocity;
            return cartesian_to_keplerian(Vec3<real>{rx, ry, real{0}},
                                          Vec3<real>{vx, vy, real{0}}, mu);
        }

    /** @brief Convert 3D Cartesian components into orbital elements. */
    template<typename real>
        requires math::Real<real>
        constexpr OrbitalElements<real> cartesian_to_keplerian(real rx, real ry, real rz,
                                                              real vx, real vy, real vz, real mu)
        {
            return cartesian_to_keplerian(Vec3<real>{rx, ry, rz}, Vec3<real>{vx, vy, vz}, mu);
        }

    /** @brief Convert planar Cartesian components into orbital elements. */
    template<typename real>
        requires math::Real<real>
        constexpr OrbitalElements<real> cartesian_to_keplerian(real rx, real ry, real vx, real vy, real mu)
        {
            return cartesian_to_keplerian(Vec2<real>{rx, ry}, Vec2<real>{vx, vy}, mu);
        }
}
