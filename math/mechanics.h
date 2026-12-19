/**
 * @file mechanics.h
 * @brief Energy, momentum and center-of-mass calculations for particle collections.
 */
#pragma once

#include "concepts.h"

#include "numerical.h"
#include "vec.h"

#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>

namespace math::mech
{
    namespace detail
    {
        constexpr void check_size(std::size_t mass_count, std::size_t vector_count)
        {
            if (!math::numeric::matching_sizes(mass_count, vector_count))
                throw std::invalid_argument("Mass and vector collections must have matching sizes");
        }

        template<typename real>
            requires math::Real<real>
            constexpr void check_mass(real mass)
            {
                if (!math::numeric::nonnegative_finite(mass))
                    throw std::invalid_argument("Mass must be finite and nonnegative");
            }

        template<typename real>
            requires math::Real<real>
            constexpr real checked_total_mass(std::span<const real> masses)
            {
                real total_mass { std::accumulate(masses.begin(), masses.end(), real{},
                        [](real sum, real mass) constexpr
                        {
                        check_mass(mass);
                        return sum + mass;
                        }) };

                if (!math::numeric::positive_finite(total_mass))
                    throw std::domain_error("Center of mass requires finite, positive total mass");

                return total_mass;
            }

        template<typename real>
            requires math::Real<real>
            constexpr Vec2<real> mass_weighted_average(std::span<const real> masses,
                    std::span<const Vec2<real>> vectors)
            {
                check_size(masses.size(), vectors.size());
                real total_mass { checked_total_mass(masses) };

                Vec2<real> average {};
                for (std::size_t i = 0; i < masses.size(); ++i)
                {
                    real weight { masses[i] / total_mass };
                    auto [x, y] = vectors[i];

                    average.x += weight * x;
                    average.y += weight * y;
                }

                return average;
            }

        template<typename real>
            requires math::Real<real>
            constexpr Vec3<real> mass_weighted_average(std::span<const real> masses,
                    std::span<const Vec3<real>> vectors)
            {
                check_size(masses.size(), vectors.size());
                real total_mass { checked_total_mass(masses) };

                Vec3<real> average {};
                for (std::size_t i = 0; i < masses.size(); ++i)
                {
                    real weight { masses[i] / total_mass };
                    auto [x, y, z] = vectors[i];

                    average.x += weight * x;
                    average.y += weight * y;
                    average.z += weight * z;
                }

                return average;
            }
    }

    /**
     * @brief Compute the total kinetic energy of a 2D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors in the chosen reference frame.
     * @return Total kinetic energy.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * \f[ K = \sum_i \frac{1}{2}m_i(v_{ix}^2 + v_{iy}^2) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real kinetic_energy(std::span<const real> masses,
                std::span<const Vec2<real>> velocities)
        {
            detail::check_size(masses.size(), velocities.size());

            real energy {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                detail::check_mass(masses[i]);
                auto [vx, vy] = velocities[i];
                real speed_squared { math::vec::squared_magnitude(vx, vy) };
                energy += (masses[i] / real{2}) * speed_squared;
            }

            return energy;
        }

    /**
     * @brief Compute the total kinetic energy of a 3D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors in the chosen reference frame.
     * @return Total kinetic energy.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * \f[ K = \sum_i \frac{1}{2}m_i\|\mathbf{v}_i\|^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real kinetic_energy(std::span<const real> masses,
                std::span<const Vec3<real>> velocities)
        {
            detail::check_size(masses.size(), velocities.size());

            real energy {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                detail::check_mass(masses[i]);
                auto [vx, vy, vz] = velocities[i];
                real speed_squared { math::vec::squared_magnitude(vx, vy, vz) };
                energy += (masses[i] / real{2}) * speed_squared;
            }

            return energy;
        }

    /**
     * @brief Compute total mechanical energy from kinetic and potential energy.
     * @param kinetic Total kinetic energy.
     * @param potential Total potential energy.
     * @return Total mechanical energy.
     * \f[ E = K + U \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real total_energy(real kinetic, real potential)
        {
            return kinetic + potential;
        }

    /**
     * @brief Compute the total linear momentum of a 2D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors in the chosen reference frame.
     * @return Total linear momentum vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * \f[ \mathbf{P} = \sum_i m_i(v_{ix},v_{iy}) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> linear_momentum(std::span<const real> masses,
                std::span<const Vec2<real>> velocities)
        {
            detail::check_size(masses.size(), velocities.size());

            Vec2<real> momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                detail::check_mass(masses[i]);
                auto [vx, vy] = velocities[i];

                momentum.x += masses[i] * vx;
                momentum.y += masses[i] * vy;
            }

            return momentum;
        }

    /**
     * @brief Compute the total linear momentum of a 3D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors in the chosen reference frame.
     * @return Total linear momentum vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * \f[ \mathbf{P} = \sum_i m_i\mathbf{v}_i \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> linear_momentum(std::span<const real> masses,
                std::span<const Vec3<real>> velocities)
        {
            detail::check_size(masses.size(), velocities.size());

            Vec3<real> momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                detail::check_mass(masses[i]);
                auto [vx, vy, vz] = velocities[i];

                momentum.x += masses[i] * vx;
                momentum.y += masses[i] * vy;
                momentum.z += masses[i] * vz;
            }

            return momentum;
        }

    /**
     * @brief Compute the center of mass of a 2D particle collection.
     * @param masses Particle masses.
     * @param positions Particle position vectors.
     * @return Center-of-mass position vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[ \mathbf{R} = \frac{\sum_i m_i\mathbf{r}_i}{\sum_i m_i} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> center_of_mass(std::span<const real> masses,
                std::span<const Vec2<real>> positions)
        {
            return detail::mass_weighted_average(masses, positions);
        }

    /**
     * @brief Compute the center of mass of a 3D particle collection.
     * @param masses Particle masses.
     * @param positions Particle position vectors.
     * @return Center-of-mass position vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[ \mathbf{R} = \frac{\sum_i m_i\mathbf{r}_i}{\sum_i m_i} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> center_of_mass(std::span<const real> masses,
                std::span<const Vec3<real>> positions)
        {
            return detail::mass_weighted_average(masses, positions);
        }

    /**
     * @brief Compute the velocity of the center of mass of a 2D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors.
     * @return Center-of-mass velocity vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[ \mathbf{V} = \frac{\sum_i m_i\mathbf{v}_i}{\sum_i m_i} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> center_of_mass_velocity(std::span<const real> masses,
                std::span<const Vec2<real>> velocities)
        {
            return detail::mass_weighted_average(masses, velocities);
        }

    /**
     * @brief Compute the velocity of the center of mass of a 3D particle collection.
     * @param masses Particle masses.
     * @param velocities Particle velocity vectors.
     * @return Center-of-mass velocity vector.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[ \mathbf{V} = \frac{\sum_i m_i\mathbf{v}_i}{\sum_i m_i} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> center_of_mass_velocity(std::span<const real> masses,
                std::span<const Vec3<real>> velocities)
        {
            return detail::mass_weighted_average(masses, velocities);
        }

    /**
     * @brief Compute the signed z-component of angular momentum in the 2D center-of-mass frame.
     * @param masses Particle masses.
     * @param positions Particle position vectors.
     * @param velocities Particle velocity vectors.
     * @return Signed z-component of total angular momentum.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[
     * \mathbf{r}'_i = \mathbf{r}_i - \mathbf{R}, \qquad
     * \mathbf{v}'_i = \mathbf{v}_i - \mathbf{V}, \qquad
     * L_z = \sum_i m_i(r'_{ix}v'_{iy} - r'_{iy}v'_{ix})
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real angular_momentum(std::span<const real> masses,
                std::span<const Vec2<real>> positions,
                std::span<const Vec2<real>> velocities)
        {
            auto [rx, ry] = center_of_mass(masses, positions);
            auto [vx, vy] = center_of_mass_velocity(masses, velocities);

            real momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                auto [px, py] = positions[i];
                auto [ux, uy] = velocities[i];

                real lz { math::vec::cross(px - rx, py - ry, ux - vx, uy - vy) };
                momentum += masses[i] * lz;
            }

            return momentum;
        }

    /**
     * @brief Compute the total angular momentum in the 3D center-of-mass frame.
     * @param masses Particle masses.
     * @param positions Particle position vectors.
     * @param velocities Particle velocity vectors.
     * @return Total angular momentum vector about the center of mass.
     * @throws std::invalid_argument If the sizes differ or a mass is invalid.
     * @throws std::domain_error If the total mass is not finite and positive.
     * \f[
     * \mathbf{r}'_i = \mathbf{r}_i - \mathbf{R}, \qquad
     * \mathbf{v}'_i = \mathbf{v}_i - \mathbf{V}, \qquad
     * \mathbf{L} = \sum_i m_i(\mathbf{r}'_i\times\mathbf{v}'_i)
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> angular_momentum(std::span<const real> masses,
                std::span<const Vec3<real>> positions,
                std::span<const Vec3<real>> velocities)
        {
            auto [rx, ry, rz] = center_of_mass(masses, positions);
            auto [vx, vy, vz] = center_of_mass_velocity(masses, velocities);

            Vec3<real> momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                auto [px, py, pz] = positions[i];
                auto [ux, uy, uz] = velocities[i];

                auto [lx, ly, lz] = math::vec::cross(px - rx, py - ry, pz - rz,
                        ux - vx, uy - vy, uz - vz);

                momentum.x += masses[i] * lx;
                momentum.y += masses[i] * ly;
                momentum.z += masses[i] * lz;
            }

            return momentum;
        }
}
