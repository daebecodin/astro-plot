/*
 * Direct Gravity (O(N^2)) and Gravitational Softening 
 */
#pragma once

#include "physical_validation.h"

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cassert>
#include <cmath>
#include <stdexcept>
#include <type_traits>

namespace math::grav
{
    namespace detail
    {
        template<Real real>
        constexpr void check_separation(real r_epsilon)
        {
            if (!math::numeric::positive(r_epsilon))
                throw std::domain_error("Softened distance must be positive");
        }
    }

    // universal gravitational constant
    constexpr double G { 6.67430e-11 };

    /// Keep the SI constant at its original precision or the wider simulation precision.
    template<math::Real real>
    using constant_type = std::common_type_t<real, double>;

    /**
     * @brief Compute the acceleration magnitude due to a point mass.
     * @param m Source mass.
     * @param r Positive separation.
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real accel_mag(real m, real r, constant_type<real> g = G)
        {
            assert(math::numeric::positive(r));
            real inv_r_squared = math::numeric::inv_square(r);
            return static_cast<real>(g * m * inv_r_squared);
        }

    /**
     * @brief Validate and square the gravitational softening length.
     * @param softening Nonnegative softening length.
     * @return Squared softening length.
     * @throws std::invalid_argument If softening is negative or non-finite.
     * \f[ \epsilon^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real checked_softening_squared(real softening)
        {
            if (!math::physical::valid_softening(softening))
                throw std::invalid_argument("Softening must be finite and nonnegative");

            return softening * softening;
        }

    /**
     * @brief Compute the squared softened separation between two bodies.
     * @param dx,dy,dz Components of the displacement between the bodies.
     * @param softening Softening length.
     * @return Squared softened distance.
     * @throws std::invalid_argument If softening is negative or non-finite.
     * \f[ r_s^2 = dx^2 + dy^2 + dz^2 + \epsilon^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance_squared(real dx, real dy, real dz, real softening)
        {
            real distance_squared { math::vec::squared_magnitude(dx, dy, dz) };
            real softening_squared { checked_softening_squared(softening) };

            return distance_squared + softening_squared;
        }

    /**
     * @brief Compute the softened separation between two bodies.
     * @param dx,dy,dz Components of the displacement between the bodies.
     * @param softening Softening length.
     * @return Softened distance.
     * @throws std::invalid_argument If softening is negative or non-finite.
     * \f[ r_s = \sqrt{dx^2 + dy^2 + dz^2 + \epsilon^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance(real dx, real dy, real dz, real softening)
        {
            return std::sqrt(softened_distance_squared(dx, dy, dz, softening));
        }

    /**
     * @brief Compute the gravitational parameter of a body.
     * @param m Mass of the body.
     * @return Gravitational parameter.
     * \f[ \mu = Gm \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real gravitational_parameter(real m, constant_type<real> g = G)
        {
            return static_cast<real>(g * m);
        }

    /**
     * @brief Compute the softened acceleration of body i due to body j.
     * @param m Mass of body j.
     * @param ix,iy,iz Position components of body i (target).
     * @param jx,jy,jz Position components of body j (source).
     * @param softening Nonnegative softening length.
     * @return Acceleration vector on body i.
     * @throws std::invalid_argument If softening is negative or non-finite.
     * @throws std::domain_error If the softened distance is zero.
     * \f[
     * \mathbf{d} = \mathbf{r}_j - \mathbf{r}_i, \qquad
     * s = \sqrt{\mathbf{d}\cdot\mathbf{d} + \epsilon^2}, \qquad
     * \mathbf{a}_i = \frac{Gm_j}{s^3}\mathbf{d}
     * \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr Vec3<real> softened_accel(real m, real ix, real iy, real iz,
                real jx, real jy, real jz, real softening, constant_type<real> g = G)
        {
            real dx { jx - ix };
            real dy { jy - iy };
            real dz { jz - iz };

            real s { softened_distance(dx, dy, dz, softening) };
            if (math::numeric::zero(s))
                throw std::domain_error("Softened distance must be nonzero");

            const real scale = gravitational_parameter(m, g) / (s * s * s);

            return {scale * dx, scale * dy, scale * dz};
        }

    /**
     * @brief Compute the softened gravitational potential energy of two bodies.
     * @param mi,mj Masses of the two bodies.
     * @param r_epsilon Softened distance between the bodies.
     * @return Gravitational potential energy.
     * @throws std::domain_error If the softened distance is not positive.
     * \f[ U = -\frac{Gm_i m_j}{r_\epsilon} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj, real r_epsilon,
                constant_type<real> g = G)
        {
            detail::check_separation(r_epsilon);

            real mu { gravitational_parameter(mj, g) };
            return -mi * (mu / r_epsilon);
        }

    /**
     * @brief Compute the squared escape velocity at a softened distance.
     * @param m Mass of the gravitating body.
     * @param r_epsilon Softened distance from the body.
     * @return Squared escape velocity.
     * @throws std::domain_error If the softened distance is not positive.
     * \f[ v_{\rm esc}^2 = \frac{2\mu}{r_\epsilon}, \quad \mu = Gm \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real escape_velocity_squared(real m, real r_epsilon,
                constant_type<real> g = G)
        {
            detail::check_separation(r_epsilon);

            real mu { gravitational_parameter(m, g) };
            return real{2} * (mu / r_epsilon);
        }

    /** @brief Compute acceleration magnitude from a 2D displacement.
     * \f[ a=\frac{Gm}{\|\mathbf{d}\|^2} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real accel_mag(real m, const Vec2<real>& displacement,
                constant_type<real> g = G)
        {
            return accel_mag(m, math::vec::magnitude(displacement), g);
        }

    /** @brief Compute acceleration magnitude from a 3D displacement.
     * \f[ a=\frac{Gm}{\|\mathbf{d}\|^2} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real accel_mag(real m, const Vec3<real>& displacement,
                constant_type<real> g = G)
        {
            return accel_mag(m, math::vec::magnitude(displacement), g);
        }

    /** @brief Compute squared softened distance from a 2D displacement.
     * \f[ r_\epsilon^2=d_x^2+d_y^2+\epsilon^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance_squared(const Vec2<real>& displacement, real softening)
        {
            const auto& [dx, dy] = displacement;
            return softened_distance_squared(dx, dy, real{0}, softening);
        }

    /** @brief Compute squared softened distance from a 3D displacement.
     * \f[ r_\epsilon^2=\|\mathbf{d}\|^2+\epsilon^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance_squared(const Vec3<real>& displacement, real softening)
        {
            const auto& [dx, dy, dz] = displacement;
            return softened_distance_squared(dx, dy, dz, softening);
        }

    /** @brief Compute softened distance from a 2D displacement.
     * \f[ r_\epsilon=\sqrt{d_x^2+d_y^2+\epsilon^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance(const Vec2<real>& displacement, real softening)
        {
            const auto& [dx, dy] = displacement;
            return softened_distance(dx, dy, real{0}, softening);
        }

    /** @brief Compute softened distance from a 3D displacement.
     * \f[ r_\epsilon=\sqrt{\|\mathbf{d}\|^2+\epsilon^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real softened_distance(const Vec3<real>& displacement, real softening)
        {
            const auto& [dx, dy, dz] = displacement;
            return softened_distance(dx, dy, dz, softening);
        }

    /** @brief Compute softened acceleration on a target body in the orbital plane.
     * @param m Source body mass.
     * @param target,source Body positions.
     * @param softening Softening length.
     * \f[ \mathbf{a}=\frac{Gm(\mathbf{r}_j-\mathbf{r}_i)}{r_\epsilon^3} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr Vec2<real> softened_accel(real m, const Vec2<real>& target,
                const Vec2<real>& source, real softening, constant_type<real> g = G)
        {
            const auto& [target_x, target_y] = target;
            const auto& [source_x, source_y] = source;
            const auto [ax, ay, az] = softened_accel(m, target_x, target_y, real{0},
                    source_x, source_y, real{0}, softening, g);
            return {ax, ay};
        }

    /** @brief Compute softened acceleration on a 3D target body.
     * @param m Source body mass.
     * @param target,source Body positions.
     * @param softening Softening length.
     * \f[ \mathbf{a}=\frac{Gm(\mathbf{r}_j-\mathbf{r}_i)}{r_\epsilon^3} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr Vec3<real> softened_accel(real m, const Vec3<real>& target,
                const Vec3<real>& source, real softening, constant_type<real> g = G)
        {
            const auto& [target_x, target_y, target_z] = target;
            const auto& [source_x, source_y, source_z] = source;
            return softened_accel(m, target_x, target_y, target_z,
                    source_x, source_y, source_z, softening, g);
        }

    /** @brief Compute gravitational potential energy from a 2D displacement.
     * \f[ U=-\frac{Gm_im_j}{\sqrt{\|\mathbf{d}\|^2+\epsilon^2}} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
                const Vec2<real>& displacement, real softening, constant_type<real> g = G)
        {
            return gravitational_potential_energy(mi, mj, softened_distance(displacement, softening), g);
        }

    /** @brief Compute gravitational potential energy from a 3D displacement.
     * \f[ U=-\frac{Gm_im_j}{\sqrt{\|\mathbf{d}\|^2+\epsilon^2}} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real gravitational_potential_energy(real mi, real mj,
                const Vec3<real>& displacement, real softening, constant_type<real> g = G)
        {
            return gravitational_potential_energy(mi, mj, softened_distance(displacement, softening), g);
        }

    /** @brief Compute squared escape velocity from a 2D displacement.
     * \f[ v_{\rm esc}^2=\frac{2Gm}{\sqrt{\|\mathbf{d}\|^2+\epsilon^2}} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real escape_velocity_squared(real m, const Vec2<real>& displacement, real softening,
                constant_type<real> g = G)
        {
            return escape_velocity_squared(m, softened_distance(displacement, softening), g);
        }

    /** @brief Compute squared escape velocity from a 3D displacement.
     * \f[ v_{\rm esc}^2=\frac{2Gm}{\sqrt{\|\mathbf{d}\|^2+\epsilon^2}} \f]
     * @param g Gravitational constant in the selected units. Defaults to SI.
     */
    template<typename real>
        requires math::Real<real>
        [[nodiscard]] constexpr real escape_velocity_squared(real m, const Vec3<real>& displacement, real softening,
                constant_type<real> g = G)
        {
            return escape_velocity_squared(m, softened_distance(displacement, softening), g);
        }
}
