#pragma once

#include "ode_embedded.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <utility>

namespace ode
{
    /** Every stage starts from the last accepted state and uses only earlier slopes. */
    template<typename Integrator, math::Real real>
    auto OdeEmbedded<Integrator, real>::step_(OdeFunction<real> auto& function, real dt) -> StepResult
    {
        auto& method = this->integrator();
        using Coefficients = typename Integrator::Coefficients;
        constexpr auto& table = Coefficients::tableau;
        auto& trial = method.trial_;
        auto& slopes = method.k_;
        method.prepare_workspace(this->get_size());
        this->evaluate(function, this->t_, this->sol_, slopes[0]);
        for (std::size_t i = 1; i < slopes.size(); ++i)
        {
            method.combine_slopes(trial, this->sol_, dt, table.a[i], i);
            const real time = this->t_ + dt * static_cast<real>(table.c[i]);
            this->evaluate(function, time, trial, slopes[i]);
        }

        /* DoPri54 and Vern65 already formed the high estimate in the last stage. */
        if constexpr (table.a.back() != table.b_high)
            method.combine_slopes(trial, this->sol_, dt, table.b_high, slopes.size());
        method.combine_slopes(low_, this->sol_, dt, table.b_low, slopes.size());
        return estimate(trial, dt, Coefficients::lower_order);
    }

    /** Reuse the old solution buffer after the controller accepts the candidate. */
    template<typename Integrator, math::Real real>
    void OdeEmbedded<Integrator, real>::commit_() noexcept
    {
        std::swap(this->sol_, this->integrator().trial_);
    }

    /** Reduce the three coordinate arrays in place without constructing particle vectors. */
    template<typename Integrator, math::Real real>
    real OdeEmbedded<Integrator, real>::field_error(const Vec3SoA<real>& initial,
                                                   const Vec3SoA<real>& high,
                                                   const Vec3SoA<real>& low) const
    {
        const auto error = [this](std::span<const real> start, std::span<const real> upper,
                                  std::span<const real> lower)
        {
            return math::error::scaled_embedded_error(start, upper, lower, this->atol_, this->rtol_);
        };
        return std::max({error(initial.x, high.x, low.x), error(initial.y, high.y, low.y),
                         error(initial.z, high.z, low.z)});
    }

    /** The leading difference scales as dt^(p+1). Limit growth when the estimates agree. */
    template<typename Integrator, math::Real real>
    auto OdeEmbedded<Integrator, real>::estimate(const State<real>& high, real dt, unsigned p) const
        -> StepResult
    {
        const real error = std::max(field_error(this->sol_.pos, high.pos, low_.pos),
                                    field_error(this->sol_.vel, high.vel, low_.vel));
        constexpr real safety = real{9} / 10;
        constexpr real shrink = real{1} / 5;
        constexpr real growth = real{5};
        const real factor = error == 0 ? growth :
            std::clamp(safety * std::pow(error, -real{1} / (p + 1)), shrink, growth);

        /* Saturate before multiplying if the proposed growth would overflow. */
        const real limit = std::numeric_limits<real>::max();
        const real next = factor > 1 && dt >= limit / factor ? limit : dt * factor;
        return {error, next};
    }
}
