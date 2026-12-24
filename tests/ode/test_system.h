/** @file test_system.h
 *  @brief Constant-velocity equations for solver tests.
 */
#pragma once

#include "ode/core/ode_state.h"
#include <cstddef>

namespace ode::testing
{
    /** @brief Supply velocity and zero acceleration for every particle. */
    template<math::Real real = double>
    struct TestSystem
    {
        /** @brief Fill all derivative components, including reused output slots. */
        void operator()(real, const State<real>& state, Derivative<real>& out) const
        {
            out.drdt = state.vel;
            for (std::size_t i = 0; i < state.size(); ++i)
            {
                out.dvdt.x[i] = real{0};
                out.dvdt.y[i] = real{0};
                out.dvdt.z[i] = real{0};
            }
        }
    };
}
