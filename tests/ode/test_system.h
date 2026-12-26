/* Constant-velocity equations for solver tests. */
#pragma once

#include "ode/core/ode_state.h"
#include <cstddef>
#include <gtest/gtest.h>

namespace astro::ode::testing
{
    /* Supply velocity and zero acceleration for every particle. */
    template<math::floating_point real = double>
    struct TestSystem
    {
        /* Fill all derivative components, including reused output slots. */
        void operator()(real, const state<real>& state, derivative<real>& out) const
        {
            auto& [drdt, dvdt] = out;
            drdt = state.vel;
            auto& [ax, ay, az] = dvdt;
            for (std::size_t i = 0; i < state.size(); ++i)
            {
                ax[i] = real{0};
                ay[i] = real{0};
                az[i] = real{0};
            }
        }
    };

    /** Verify that repeated evaluations use the same derivative buffer. */
    template<math::floating_point real>
    struct CheckedStage
    {
        std::size_t expected_size;
        const real* buffer{};

        void operator()(real t, const state<real>& state, derivative<real>& out)
        {
            ASSERT_TRUE(out.valid_size());
            ASSERT_EQ(out.size(), expected_size);
            if (buffer)
                EXPECT_EQ(buffer, out.dvdt.x.data());
            buffer = out.dvdt.x.data();
            TestSystem<real>{}(t, state, out);
        }
    };
}
