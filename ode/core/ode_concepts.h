/**
 * @file ode_concepts.h
 * @brief Compile-time requirements for derivative callbacks and N-body systems.
 */
#pragma once

#include "ode_state.h"
#include "math/concepts.h"
#include "math/grav.h"

#include <concepts>
#include <span>

namespace ode
{
    /**
     * @brief Checks whether a callable can evaluate the equations of motion.
     * @tparam Function Callable accepting time, state and derivative storage.
     * @tparam real Floating-point type for time and particle data.
     *
     * The solver supplies a read-only state and reuses the output storage.
     * Each evaluation must overwrite every drdt and dvdt component, including zeros.
     */
    template<typename Function, typename real>
    concept OdeFunction = math::Real<real> &&
        requires(Function& function, real t,
                 const State<real>& state, Derivative<real>& out)
        {
            { function(t, state, out) } -> std::same_as<void>;
        };

    /**
     * @brief A const derivative callback exposing masses and gravity parameters.
     * @tparam System Physical system supplying particles in solver storage order.
     * @tparam real Floating-point type of the state and masses.
     * @note The integrator must still validate physical values and body ordering.
     */
    template<typename System, typename real>
    concept NBodySystem = OdeFunction<const System, real> &&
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
