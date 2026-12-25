/**
 * @file mechanics.h
 * @brief Energy, momentum and center-of-mass calculations for particle collections.
 */
#pragma once

#include "physical_validation.h"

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
                if (!math::physical::valid_mass(mass))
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

                if (!math::physical::valid_total_mass(total_mass))
                    throw std::domain_error("Center of mass requires finite, positive total mass");

                return total_mass;
            }

        template<math::Real real>
        constexpr void add_weighted(Vec2<real>& sum, const Vec2<real>& value, real weight)
        {
            auto& [total_x, total_y] = sum;
            const auto& [x, y] = value;
            total_x += weight * x;
            total_y += weight * y;
        }

        template<math::Real real>
        constexpr Vec2<real> relative(const Vec2<real>& value, const Vec2<real>& center)
        {
            const auto& [x, y] = value;
            const auto& [cx, cy] = center;
            return {x - cx, y - cy};
        }

        template<math::Real real>
        constexpr void add_weighted(Vec3<real>& sum, const Vec3<real>& value, real weight)
        {
            auto& [total_x, total_y, total_z] = sum;
            const auto& [x, y, z] = value;
            total_x += weight * x;
            total_y += weight * y;
            total_z += weight * z;
        }

        template<math::Real real>
        constexpr Vec3<real> relative(const Vec3<real>& value, const Vec3<real>& center)
        {
            const auto& [x, y, z] = value;
            const auto& [cx, cy, cz] = center;
            return {x - cx, y - cy, z - cz};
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
                    add_weighted(average, vectors[i], masses[i] / total_mass);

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
                    add_weighted(average, vectors[i], masses[i] / total_mass);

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
                const auto& [vx, vy] = velocities[i];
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
                const auto& [vx, vy, vz] = velocities[i];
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
                detail::add_weighted(momentum, velocities[i], masses[i]);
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
                detail::add_weighted(momentum, velocities[i], masses[i]);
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
            const auto center = center_of_mass(masses, positions);
            const auto drift = center_of_mass_velocity(masses, velocities);
            real momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                const auto r = detail::relative(positions[i], center);
                const auto v = detail::relative(velocities[i], drift);
                momentum += masses[i] * math::vec::cross(r, v);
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
            const auto center = center_of_mass(masses, positions);
            const auto drift = center_of_mass_velocity(masses, velocities);
            Vec3<real> momentum {};
            for (std::size_t i = 0; i < masses.size(); ++i)
            {
                const auto r = detail::relative(positions[i], center);
                const auto v = detail::relative(velocities[i], drift);
                detail::add_weighted(momentum, math::vec::cross(r, v), masses[i]);
            }
            return momentum;
        }
}
