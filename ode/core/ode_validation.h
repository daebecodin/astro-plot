/** @file ode_validation.h
 * @brief Shared solver lifecycle and time checks.
 */
#pragma once

#include "math/concepts.h"
#include "math/numerical.h"

#include <stdexcept>

namespace ode
{
    /// Require a positive, finite step length.
    template<math::Real real>
    [[nodiscard]] constexpr bool valid_timestep(real dt) noexcept
    {
        return math::numeric::positive_finite(dt);
    }

    /// @throws std::invalid_argument If the requested timestep is invalid.
    template<math::Real real>
    constexpr void check_timestep(real dt)
    {
        if (!valid_timestep(dt))
            throw std::invalid_argument("Timestep must be positive and finite");
    }

    /// Reject overflow and steps lost to floating-point rounding.
    template<math::Real real>
    [[nodiscard]] constexpr bool time_advances(real current, real next) noexcept
    {
        return math::numeric::finite(next) && next > current;
    }

    /// @throws std::logic_error If initial conditions have not been loaded.
    constexpr void check_initialized(bool initialized)
    {
        if (!initialized)
            throw std::logic_error("Uninitialized state");
    }
}
