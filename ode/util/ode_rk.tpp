#pragma once

#include "ode_rk.h"

namespace ode
{
    /** Reuse each stage across steps. The callback overwrites its contents on every evaluation. */
    template<math::Real real, std::size_t stages>
    void OdeRK<real, stages>::prepare_workspace(std::size_t n)
    {
        for (Derivative<real>& stage : k_)
        {
            const bool resize_required = stage.size() != n;
            if (resize_required)
            {
                stage.resize(n);
            }
        }
    }
}
