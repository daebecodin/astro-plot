/**
 * @file ode_state.h
 * @brief Particle states and their time derivatives for N-body integration.
 */
#pragma once

#include "math/concepts.h"
#include "math/numerical.h"
#include "math/vec3_soa.h"
#include <cstddef>

namespace ode 
{
    /**
     * @brief Stores the positions and velocities of all particles at one instant.
     * @tparam real Floating-point type used for each component.
     *
     * Particle \f$i\f$ has state \f$\mathbf{y}_i = (\mathbf{r}_i, \mathbf{v}_i)\f$.
     * The same index identifies that particle in both fields.
     */
    template<typename real>
        requires math::Real<real>
        struct State
        {
            Vec3SoA<real> pos; ///< Particle positions \f$\mathbf{r}_i\f$.
            Vec3SoA<real> vel; ///< Particle velocities \f$\mathbf{v}_i\f$.

            /**
             * @brief Count particles using position storage.
             * @return The count reported by pos.size().
             */
            constexpr std::size_t size() const noexcept
            {
                return pos.size();
            }

            /**
             * @brief Check that every position has a corresponding velocity.
             * @return True if all six component arrays have the same length.
             */
            constexpr bool valid_size() const noexcept
            {
                const bool valid_pos = pos.equal_dimensions();
                const bool valid_vel = vel.equal_dimensions();
                const bool valid_size = math::numeric::matching_sizes(pos.size(), vel.size());

                return valid_pos && valid_vel && valid_size;
            }


            /**
             * @brief Reserve position and velocity storage while preserving the particle count.
             * @param n Minimum capacity in particles.
             * @throws std::length_error If n exceeds the maximum array size.
             * @throws std::bad_alloc If storage allocation fails.
             */
            constexpr void reserve(std::size_t n)
            {
                pos.reserve(n);
                vel.reserve(n);
            }

            /**
             * @brief Resize both fields, preserving retained particles and zeroing new entries.
             * @param n Desired particle count.
             * @throws std::length_error If n exceeds the maximum array size.
             * @throws std::bad_alloc If storage allocation fails.
             */
            constexpr void resize(std::size_t n)
            {
                reserve(n);
                pos.resize(n);
                vel.resize(n);
            }

        };

    /**
     * @brief Stores the time derivative of a particle state.
     * @tparam real Floating-point type used for each component.
     *
     * For each particle in the corresponding State, the equations of motion are
     * \f[
     * \frac{d\mathbf{r}_i}{dt} = \mathbf{v}_i, \qquad
     * \frac{d\mathbf{v}_i}{dt} = \mathbf{a}_i.
     * \f]
     */
    template<typename real>

        requires math::Real<real>
        struct Derivative
        {
            Vec3SoA<real> drdt; ///< Position derivatives (velocities).
            Vec3SoA<real> dvdt; ///< Velocity derivatives (accelerations).

            /**
             * @brief Count particles using position derivative storage.
             * @return The count reported by drdt.size().
             */
            constexpr std::size_t size() const noexcept
            {
                return drdt.size();
            }

            /**
             * @brief Check that both derivative fields cover the same number of particles.
             * @return True if all six component arrays have the same length.
             */
            constexpr bool valid_size() const noexcept
            {
                const bool valid_drdt = drdt.equal_dimensions();
                const bool valid_dvdt = dvdt.equal_dimensions();
                const bool valid_size = math::numeric::matching_sizes(drdt.size(), dvdt.size());

                return valid_drdt && valid_dvdt && valid_size;
            }


            /**
             * @brief Reserve space for both derivatives while preserving the particle count.
             * @param n Minimum capacity in particles.
             * @throws std::length_error If n exceeds the maximum array size.
             * @throws std::bad_alloc If storage allocation fails.
             */
            constexpr void reserve(std::size_t n)
            {
                drdt.reserve(n);
                dvdt.reserve(n);
            }

            /**
             * @brief Resize both derivative fields, preserving retained values and zeroing new entries.
             * @param n Desired particle count.
             * @throws std::length_error If n exceeds the maximum array size.
             * @throws std::bad_alloc If storage allocation fails.
             */
            constexpr void resize(std::size_t n)
            {
                reserve(n);
                drdt.resize(n);
                dvdt.resize(n);
            }

        };
}
