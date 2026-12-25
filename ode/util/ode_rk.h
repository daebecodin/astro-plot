/**
 * @file ode_rk.h
 * @brief Shared storage for Runge–Kutta stage derivatives.
 */
#pragma once

#include "math/concepts.h"
#include "ode/core/ode_state.h"

#include <array>
#include <cstddef>

namespace ode
{
    /**
     * @brief Own reusable derivative buffers for one Runge–Kutta method.
     * @tparam real Floating-point scalar type.
     * @tparam stages Number of stages fixed by the concrete integrator.
     *
     * Each stage stores position and velocity derivatives for all particles.
     * Particle storage is allocated when the integrator prepares the workspace.
     */
    template<math::Real real, std::size_t stages>
    class OdeRK
    {
        static_assert(stages > 0, "Runge-Kutta requires at least one stage");

        protected:
            /// One independent derivative buffer per stage.
            std::array<Derivative<real>, stages> k_;

            /**
             * @brief Resize stages whose particle count has changed.
             * @param n Number of particles in the current solution.
             * @note Retained entries are not cleared. Each evaluation must overwrite them.
             * @throws std::length_error If n exceeds the maximum array size.
             * @throws std::bad_alloc If storage allocation fails.
             */
            void prepare_workspace(std::size_t n);
    };
}

#include "ode_rk.tpp"
