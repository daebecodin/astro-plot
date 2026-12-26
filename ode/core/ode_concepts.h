/** @file */
#pragma once

#include "ode_state.h"
#include "math/concepts.h"
#include "math/grav.h"

#include <concepts>
#include <span>

namespace astro::ode
{
    /** The same callback runs as an lvalue after each accepted step. */
    template<typename Callback>
    concept step_observer = std::invocable<Callback&>;

    /** Each callback reads a stage state and must overwrite every derivative, including zeros. */
    template<typename Function, typename real>
    concept ode_function = math::floating_point<real> &&
        requires(Function& function, real t,
                 const state<real>& state, derivative<real>& out)
        {
            { function(t, state, out) } -> std::same_as<void>;
        };

    /**
     * A const derivative callback with masses and gravity settings.
     * The integrator still checks body order and physical constraints.
     */
    template<typename System, typename real>
    concept nbody_system = ode_function<const System, real> &&
        requires(const System& system)
        {
            { system.particles().masses() }
                -> std::same_as<std::span<const real>>;
            { system.config().G }
                -> std::convertible_to<math::grav::constant_type<real>>;
            { system.config().softening }
                -> std::convertible_to<real>;
        };
}
