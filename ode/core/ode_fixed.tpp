#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace ode
{
    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::step(Function& function)
    {
        step(function, this->dt_);
    }

    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::step(Function& function, real dt)
    {
        if (!this->initialized_)
        {
            throw std::logic_error("Uninitialized state");
        }

        const bool dt_valid = math::numeric::positive_finite(dt);
        if (!dt_valid)
        {
            throw std::invalid_argument("Timestep must be positive and finite");
        }

        // A positive timestep can round away at large simulation times.
        const real next_t = this->t_ + dt;
        const bool time_advances = math::numeric::finite(next_t) && next_t > this->t_;
        if (!time_advances)
        {
            throw std::range_error("Timestep must advance time to a finite value");
        }

        this->integrator().step_(function, dt);
        this->t_ = next_t;
        ++this->nstep_;

        if (this->should_check_integrity())
        {
            this->check_sol_integrity();
        }
    }

    // Implemented from: https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L192-L206
    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::solve_fixed(Function& function, real duration,
                                                 EndpointPolicy policy)
    {
        this->check_pre_solve(duration);

        const real tend = this->t_ + duration;
        const bool valid_target = math::numeric::finite(tend) && tend > this->t_;
        if (!valid_target)
        {
            throw std::range_error("Integration target must advance time to a finite value");
        }

        solve_fixed_(function, tend, policy);
    }

    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::solve_steps(Function& function, std::size_t steps)
    {
        if (steps == 0)
        {
            return;
        }

        this->check_pre_solve();
        for (std::size_t i = 0; i < steps; ++i)
        {
            step(function);
        }
    }

    // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode.c#L1010-L1016
    // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode_impl.h#L125
    template<typename Integrator, math::Real real>
    real OdeFixed<Integrator, real>::roundoff_tolerance() const noexcept
    {
        constexpr real safety_factor = real{100};
        constexpr real epsilon = std::numeric_limits<real>::epsilon();
        constexpr real factor = safety_factor * epsilon;

        // Scale before adding so large finite times cannot overflow the sum.
        return factor * std::abs(this->t_) + factor * std::abs(this->dt_);
    }

    // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode.c#L1010-L1016
    template<typename Integrator, math::Real real>
    bool OdeFixed<Integrator, real>::solve_done(real tend) const noexcept
    {
        const real remaining = std::abs(tend - this->t_);
        const real tolerance = roundoff_tolerance();
        const bool exact_match = this->t_ == tend;
        const bool tolerance_small = tolerance < this->dt_ / real{2};
        return exact_match || (tolerance_small && remaining <= tolerance);
    }

    // Implemented from: https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L182-L190
    // Implemented from: https://rebound.hanno-rein.de/ipython_examples/WHFast/
    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::solve_fixed_(Function& function, real tend,
                                                  EndpointPolicy policy)
    {
        const bool exact = policy == EndpointPolicy::Exact;
        while (this->t_ < tend)
        {
            const real remaining = tend - this->t_;
            const real next_t = this->t_ + this->dt_;

            // Compare the two actual clock readings when a full step crosses the target.
            if (next_t > tend)
            {
                const bool before = policy == EndpointPolicy::FixedStepBefore;
                const bool nearest = policy == EndpointPolicy::FixedStepNearest;
                const bool current_is_closer = remaining <= next_t - tend;
                if (before || (nearest && current_is_closer))
                {
                    break;
                }
            }

            const real dt = exact ? std::min(this->dt_, remaining) : this->dt_;
            step(function, dt);

            // A roundoff tolerance must not stop FixedStepAfter below the target.
            if (exact && solve_done(tend))
            {
                break;
            }
        }
    }
}
