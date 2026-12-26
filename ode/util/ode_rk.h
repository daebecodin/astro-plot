/** @file */
#pragma once

#include "math/concepts.h"
#include "ode/core/ode_state.h"

#include <array>
#include <cstddef>

namespace astro::ode
{
    /** The method fixes the stage count. Each stage stores derivatives for all particles. */
    template<math::floating_point real, std::size_t stages>
    class ode_rk
    {
        static_assert(stages > 0, "Runge-Kutta requires at least one stage");

        protected:
            /** One independent derivative buffer per stage. */
            std::array<derivative<real>, stages> k_;

            /**
             * Resize only when the particle count changes. Overwrite every retained entry on
             * evaluation.
             */
            void prepare_workspace(std::size_t n);

            /** Build a stage or estimate from the first count slopes of this attempt. */
            template<math::floating_point weight>
            void combine_slopes(state<real>& out, const state<real>& initial, real dt,
                                const std::array<weight, stages>& weights, std::size_t count);
    };
}

#include "ode_rk.tpp"
