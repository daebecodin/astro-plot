/** @file */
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

    /** Check that both fields contain the same number of complete vectors. */
    template<math::Real real>
    [[nodiscard]] constexpr bool matching_fields(const Vec3SoA<real>& first,
                                                  const Vec3SoA<real>& second) noexcept
    {
        return equal_dimensions(first) && equal_dimensions(second) && first.size() == second.size();
    }

    /** Check all position and velocity component lengths. */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_size(const State<real>& state) noexcept
    {
        const auto& [pos, vel] = state;
        return matching_fields(pos, vel);
    }

    /** Check all velocity and acceleration component lengths. */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_size(const Derivative<real>& slope) noexcept
    {
        const auto& [drdt, dvdt] = slope;
        return matching_fields(drdt, dvdt);
    }

    /** Position and velocity at index i belong to the same particle. */
    template<math::Real real>
    struct State
    {
        Vec3SoA<real> pos; /**< Particle positions. */
        Vec3SoA<real> vel; /**< Particle velocities. */

        /** Count particles using the position field. */
        constexpr std::size_t size() const noexcept
        {
            return pos.size();
        }

        /** Check that all six coordinate arrays have equal length. */
        [[nodiscard]] constexpr bool valid_size() const noexcept
        {
            return ode::valid_size(*this);
        }

        /** Reserve space for both fields without changing the particle count. */
        constexpr void reserve(std::size_t n)
        {
            pos.reserve(n);
            vel.reserve(n);
        }

        /** Keep existing particles and zero new positions and velocities. */
        constexpr void resize(std::size_t n)
        {
            reserve(n);
            pos.resize(n);
            vel.resize(n);
        }
    };

    /** Each particle contributes dr/dt = v and dv/dt = a. */
    template<math::Real real>
    struct Derivative
    {
        Vec3SoA<real> drdt; /**< Position derivatives (velocities). */
        Vec3SoA<real> dvdt; /**< Velocity derivatives (accelerations). */

        /** Count particles using the position derivative. */
        constexpr std::size_t size() const noexcept
        {
            return drdt.size();
        }

        /** Check that all six derivative arrays have equal length. */
        [[nodiscard]] constexpr bool valid_size() const noexcept
        {
            return ode::valid_size(*this);
        }

        /** Reserve both derivative fields without changing their size. */
        constexpr void reserve(std::size_t n)
        {
            drdt.reserve(n);
            dvdt.reserve(n);
        }

        /** Keep existing derivatives and zero new entries. */
        constexpr void resize(std::size_t n)
        {
            reserve(n);
            drdt.resize(n);
            dvdt.resize(n);
        }
    };

    /** Reject inconsistent lengths before scanning for non-finite coordinates. */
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
    /** Apply target += scale × source in place. All component lengths must match. */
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

    /** Apply y += h k to position and velocity after checking both field sizes. */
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
