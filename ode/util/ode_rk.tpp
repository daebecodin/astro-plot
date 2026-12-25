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
            const bool resize_required = stage.size() != n || !stage.valid_size();
            if (resize_required)
            {
                stage.resize(n);
            }
        }
    }

    template<math::Real real, std::size_t stages>
    template<math::Real weight>
    void OdeRK<real, stages>::combine_slopes(State<real>& out, const State<real>& initial, real dt,
                                            const std::array<weight, stages>& weights, std::size_t count)
    {
        if constexpr (std::same_as<weight, real>)
        {
            out = initial;
            for (std::size_t j = 0; j < count; ++j)
                if (weights[j] != 0)
                    add_scaled(out, k_[j], dt * weights[j]);
        }
        else
        {
            /* Keep the running sums wide until the complete stage is ready for the callback. */
            for (std::size_t j = 0; j < count; ++j)
                if (!k_[j].valid_size() || k_[j].size() != initial.size())
                    throw std::invalid_argument("State and derivative dimensions must match");

            out.resize(initial.size());
            for (std::size_t i = 0; i < initial.size(); ++i)
            {
                weight x{}, y{}, z{}, vx{}, vy{}, vz{};
                for (std::size_t j = 0; j < count; ++j)
                {
                    const auto& [r, v] = k_[j];
                    const weight w = weights[j];
                    x += w * r.x[i];
                    y += w * r.y[i];
                    z += w * r.z[i];
                    vx += w * v.x[i];
                    vy += w * v.y[i];
                    vz += w * v.z[i];
                }
                out.pos.x[i] = static_cast<real>(initial.pos.x[i] + dt * x);
                out.pos.y[i] = static_cast<real>(initial.pos.y[i] + dt * y);
                out.pos.z[i] = static_cast<real>(initial.pos.z[i] + dt * z);
                out.vel.x[i] = static_cast<real>(initial.vel.x[i] + dt * vx);
                out.vel.y[i] = static_cast<real>(initial.vel.y[i] + dt * vy);
                out.vel.z[i] = static_cast<real>(initial.vel.z[i] + dt * vz);
            }
        }
    }
}
