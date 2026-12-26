#pragma once

#include "ode_rk.h"

namespace astro::ode
{
    /** Reuse each stage across steps. The callback overwrites its contents on every evaluation. */
    template<math::floating_point real, std::size_t stages>
    void ode_rk<real, stages>::prepare_workspace(std::size_t n)
    {
        for (derivative<real>& stage : k_)
        {
            const bool resize_required = stage.size() != n || !stage.valid_size();
            if (resize_required)
            {
                stage.resize(n);
            }
        }
    }

    template<math::floating_point real, std::size_t stages>
    template<math::floating_point weight>
    void ode_rk<real, stages>::combine_slopes(state<real>& out, const state<real>& initial, real dt,
                                              const std::array<weight, stages>& weights,
                                              std::size_t count)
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
            const auto& [x0, y0, z0] = initial.pos;
            const auto& [vx0, vy0, vz0] = initial.vel;
            auto& [px, py, pz] = out.pos;
            auto& [ux, uy, uz] = out.vel;
            for (std::size_t i = 0; i < initial.size(); ++i)
            {
                weight x{}, y{}, z{}, vx{}, vy{}, vz{};
                for (std::size_t j = 0; j < count; ++j)
                {
                    const auto& [drdt, dvdt] = k_[j];
                    const auto& [rx, ry, rz] = drdt;
                    const auto& [ax, ay, az] = dvdt;
                    const weight w = weights[j];
                    x += w * rx[i];
                    y += w * ry[i];
                    z += w * rz[i];
                    vx += w * ax[i];
                    vy += w * ay[i];
                    vz += w * az[i];
                }
                px[i] = static_cast<real>(x0[i] + dt * x);
                py[i] = static_cast<real>(y0[i] + dt * y);
                pz[i] = static_cast<real>(z0[i] + dt * z);
                ux[i] = static_cast<real>(vx0[i] + dt * vx);
                uy[i] = static_cast<real>(vy0[i] + dt * vy);
                uz[i] = static_cast<real>(vz0[i] + dt * vz);
            }
        }
    }
}
