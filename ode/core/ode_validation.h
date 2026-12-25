/** @file */
#pragma once

#include "math/concepts.h"
#include "math/numerical.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace ode
{
    /** Require a positive, finite step length. */
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_timestep(real dt) noexcept
    {
        return math::numeric::positive_finite(dt);
    }

    /** Reject nonpositive or non-finite timesteps with std::invalid_argument. */
    template<math::Real real>
    constexpr void check_timestep(real dt)
    {
        if (!valid_timestep(dt))
            throw std::invalid_argument("Timestep must be positive and finite");
    }

    /** Reject overflow and steps lost to floating-point rounding. */
    template<math::Real real>
    [[nodiscard]] constexpr bool time_advances(real current, real next) noexcept
    {
        return math::numeric::finite(next) && next > current;
    }

    namespace detail
    {
        template<math::Real real>
        real next_time(real t, real dt)
        {
            check_timestep(dt);

            /* A positive timestep can round away at large simulation times. */
            const real next_t = t + dt;
            if (!time_advances(t, next_t))
                throw std::range_error("Timestep must advance time to a finite value");
            return next_t;
        }

        /** Reject durations lost to rounding before entering the integration loop. */
        template<math::Real real>
        real target_time(real t, real duration)
        {
            if (!math::numeric::positive_finite(duration))
                throw std::invalid_argument("Invalid value for duration");

            const real target = t + duration;
            if (!time_advances(t, target))
                throw std::range_error("Integration target must advance time to a finite value");
            return target;
        }

        /*
         * SUNDIALS ARKode roundoff scale. Scale before adding to avoid overflow.
         * https://github.com/LLNL/sundials/blob/main/src/arkode/arkode.c#L1010-L1016
         */
        template<math::Real real>
        [[nodiscard]] real roundoff_tolerance(real t, real dt) noexcept
        {
            constexpr real factor = real{100} * std::numeric_limits<real>::epsilon();
            return factor * std::abs(t) + factor * std::abs(dt);
        }

        /** Require equality when roundoff could hide half a step. */
        template<math::Real real>
        [[nodiscard]] bool solve_done(real t, real dt, real target) noexcept
        {
            const real remaining = std::abs(target - t);
            const real tolerance = roundoff_tolerance(t, dt);
            const bool tolerance_small = tolerance < dt / real{2};
            return t == target || (tolerance_small && remaining <= tolerance);
        }
    }

    /** Throw std::logic_error until initial conditions have been loaded. */
    constexpr void check_initialized(bool initialized)
    {
        if (!initialized)
            throw std::logic_error("Uninitialized state");
    }
}
