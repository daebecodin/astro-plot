/** @file */
#pragma once

#include "math/concepts.h"
#include "math/numerical.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace astro::ode
{
    /** Require a positive, finite step length. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool valid_timestep(real dt) noexcept
    {
        return numeric::positive_finite(dt);
    }

    /** Reject nonpositive or non-finite timesteps with std::invalid_argument. */
    template<math::floating_point real>
    constexpr void check_timestep(real dt)
    {
        if (!valid_timestep(dt))
            throw std::invalid_argument("Timestep must be positive and finite");
    }

    /** Equal bounds restrict the controller to one timestep. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool valid_timestep_bounds(real minimum, real maximum) noexcept
    {
        return valid_timestep(minimum) && valid_timestep(maximum) && minimum <= maximum;
    }

    template<math::floating_point real>
    constexpr void check_timestep_bounds(real minimum, real maximum)
    {
        if (!valid_timestep_bounds(minimum, maximum))
            throw std::invalid_argument("Timestep bounds must be positive, finite and ordered");
    }

    /** Apply the solver's bounds even when set_dt is called through OdeBase. */
    template<typename Integrator, math::floating_point real>
    constexpr void check_timestep(const Integrator& solver, real dt)
    {
        check_timestep(dt);
        if constexpr (requires { solver.get_dt_min(); solver.get_dt_max(); })
        {
            if (!numeric::in_closed_range(dt, solver.get_dt_min(), solver.get_dt_max()))
                throw std::invalid_argument("Timestep outside configured bounds");
        }
    }

    /** A non-finite controller result indicates a failed calculation. */
    template<math::floating_point real>
    constexpr void check_proposed_timestep(real dt)
    {
        if (!numeric::finite(dt))
            throw std::range_error("Proposed timestep must be finite");
    }

    /** Reject overflow and steps lost to floating-point rounding. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool time_advances(real current, real next) noexcept
    {
        return numeric::finite(next) && next > current;
    }

    namespace detail
    {
        template<math::floating_point real>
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
        template<math::floating_point real>
        real target_time(real t, real duration)
        {
            if (!numeric::positive_finite(duration))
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
        template<math::floating_point real>
        [[nodiscard]] real roundoff_tolerance(real t, real dt) noexcept
        {
            constexpr real factor = real{100} * std::numeric_limits<real>::epsilon();
            return factor * std::abs(t) + factor * std::abs(dt);
        }

        /** Require equality when roundoff could hide half a step. */
        template<math::floating_point real>
        [[nodiscard]] bool solve_done(real t, real dt, real target) noexcept
        {
            const real remaining = std::abs(target - t);
            const real tolerance = roundoff_tolerance(t, dt);
            const bool tolerance_small = tolerance < dt / real{2};
            return t == target || (tolerance_small && remaining <= tolerance);
        }
    }

    /** An invalid error estimate cannot justify either acceptance or a retry. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool valid_error(real error) noexcept
    {
        return numeric::nonnegative_finite(error);
    }

    template<math::floating_point real>
    constexpr void check_error(real error)
    {
        if (!valid_error(error))
            throw std::domain_error("Normalized error must be finite and nonnegative");
    }

    /** A validated error of one lies exactly on the tolerance boundary. */
    template<math::floating_point real>
    [[nodiscard]] constexpr bool accept_step(real error) noexcept
    {
        return error <= real{1};
    }

    /** A retry must use a smaller step even after applying the timestep bounds. */
    template<math::floating_point real>
    constexpr void check_retry(real dt, real proposed, std::size_t retries, std::size_t limit)
    {
        if (proposed >= dt)
            throw std::runtime_error("Rejected step requires a smaller timestep");
        if (retries >= limit)
            throw std::runtime_error("Adaptive step retry limit reached");
    }

    /** Throw std::logic_error until initial conditions have been loaded. */
    constexpr void check_initialized(bool initialized)
    {
        if (!initialized)
            throw std::logic_error("Uninitialized state");
    }
}
