/**
 * @file ode_state.h
 * @brief Particle states and their time derivatives for N-body integration.
 */
#pragma once

#include "math/concepts.h"
#include "math/numerical.h"
#include "math/vec3_soa.h"
#include <cstddef>
#include <stdexcept>
#include <type_traits>

namespace ode
{
    template<math::Real real>
    struct State;

    template<math::Real real>
    struct Derivative;

    /// @brief Check that both fields contain the same number of complete vectors.
    template<math::Real real>
    [[nodiscard]] constexpr bool matching_fields(const Vec3SoA<real>& first,
                                                  const Vec3SoA<real>& second) noexcept
    {
        return equal_dimensions(first) && equal_dimensions(second) && first.size() == second.size();
    }

    /// @brief Check all position and velocity component lengths.
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_size(const State<real>& state) noexcept
    {
        const auto& [pos, vel] = state;
        return matching_fields(pos, vel);
    }

    /// @brief Check all velocity and acceleration component lengths.
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_size(const Derivative<real>& slope) noexcept
    {
        const auto& [drdt, dvdt] = slope;
        return matching_fields(drdt, dvdt);
    }

    /**
     * @brief Stores the positions and velocities of all particles at one instant.
     * @tparam real Floating-point type used for each component.
     *
     * Particle \f$i\f$ has state \f$\mathbf{y}_i = (\mathbf{r}_i, \mathbf{v}_i)\f$.
     * The same index identifies that particle in both fields.
     */
    template<math::Real real>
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
        [[nodiscard]] constexpr bool valid_size() const noexcept
        {
            return ode::valid_size(*this);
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
    template<math::Real real>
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
        [[nodiscard]] constexpr bool valid_size() const noexcept
        {
            return ode::valid_size(*this);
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

    /**
     * @brief Check all component lengths before reading particles.
     * @throws std::logic_error If the six component lengths differ.
     * @throws std::runtime_error If any position or velocity is non-finite.
     */
    template<math::Real real>
    void check_sol_integrity(const State<real>& state)
    {
        if (!valid_size(state))
            throw std::logic_error("Invalid solution");

        const auto& [positions, velocities] = state;
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            const bool valid_pos = math::numeric::finite(positions.at(i));
            const bool valid_vel = math::numeric::finite(velocities.at(i));
            if (!valid_pos || !valid_vel)
                throw std::runtime_error("Position and Velocity storage invalid");
        }
    }

    namespace detail
    {
        template<math::Real real>
        constexpr void accumulate_field(Vec3SoA<real>& target, const Vec3SoA<real>& source, real scale)
        {
            auto& [tx, ty, tz] = target;
            const auto& [sx, sy, sz] = source;
            for (std::size_t i = 0; i < target.size(); ++i)
            {
                tx[i] += scale * sx[i];
                ty[i] += scale * sy[i];
                tz[i] += scale * sz[i];
            }
        }

    }
    /**
     * @brief Apply \f$y \gets y + h x\f$ to a single vector field in place.
     * @param target Field to update, such as velocity or position.
     * @param source Field to scale, such as acceleration or velocity.
     * @param scale Signed step or stage weight.
     * @throws std::invalid_argument If any component length differs.
     */
    template<math::Real real>
    constexpr void add_scaled(Vec3SoA<real>& target, const Vec3SoA<real>& source,
                              std::type_identity_t<real> scale)
    {
        const bool compatible = matching_fields(target, source);
        if (!compatible)
        {
            throw std::invalid_argument("Vector field dimensions must match");
        }

        detail::accumulate_field(target, source, scale);
    }

    /**
     * @brief Apply the scaled derivative update \f$y \gets y + h k\f$ in place.
     * @param state Positions and velocities to update.
     * @param slope Derivatives for the same particles, in the same order.
     * @param scale Signed stage weight including the timestep.
     * @throws std::invalid_argument If any component length differs.
     */
    template<math::Real real>
    constexpr void add_scaled(State<real>& state, const Derivative<real>& slope,
                              std::type_identity_t<real> scale)
    {
        const bool compatible = valid_size(state) && valid_size(slope)
                             && state.size() == slope.size();
        if (!compatible)
        {
            throw std::invalid_argument("State and derivative dimensions must match");
        }

        auto& [pos, vel] = state;
        const auto& [drdt, dvdt] = slope;
        detail::accumulate_field(pos, drdt, scale);
        detail::accumulate_field(vel, dvdt, scale);
    }
}
