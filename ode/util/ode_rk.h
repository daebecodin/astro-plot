/** @file */
#pragma once

#include "math/concepts.h"
#include "ode/core/ode_state.h"

#include <array>
#include <cstddef>

namespace ode
{
    /** The method fixes the stage count. Each stage stores derivatives for all particles. */
    template<math::Real real, std::size_t stages>
    class OdeRK
    {
        static_assert(stages > 0, "Runge-Kutta requires at least one stage");

        protected:
            /** One independent derivative buffer per stage. */
            std::array<Derivative<real>, stages> k_;

            /**
             * Resize only when the particle count changes. Overwrite every retained entry on
             * evaluation.
             */
            void prepare_workspace(std::size_t n);
    };
}

#include "ode_rk.tpp"
