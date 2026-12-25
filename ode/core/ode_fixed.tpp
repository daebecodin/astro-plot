#pragma once

#include "ode_fixed.h"

#include <algorithm>

namespace ode
{
    namespace detail
    {
        /** When a full step overshoots, Nearest keeps the earlier time on an exact tie. */
        template<math::Real real>
        bool stop_before_step(real t, real dt, real target, EndpointPolicy policy)
        {
            const real next = t + dt;
            if (next <= target)
                return false;
            const bool before = policy == EndpointPolicy::FixedStepBefore;
            const bool nearest = policy == EndpointPolicy::FixedStepNearest;
            return before || (nearest && target - t <= next - target);
        }
    }

    /**
     * Validate the next time before touching the state. Advance the clock and counter
     * only after the concrete solver completes its update.
     */
    template<typename Integrator, math::Real real>
    void OdeFixed<Integrator, real>::step(OdeFunction<real> auto& function, real dt)
    {
        check_initialized(this->is_initialized());
        const real next = detail::next_time(this->t_, dt);

        this->integrator().step_(function, dt);
        this->t_ = next;
        ++this->nstep_;
        if (should_check_integrity(*this))
            check_sol_integrity(this->get_sol());
    }

    /* https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L182-L206 */
    /** Advance by duration. Only Exact may shorten a step or stop within roundoff. */
    template<typename Integrator, math::Real real, OdeFunction<real> Function>
    void solve(OdeFixed<Integrator, real>& solver, Function& function,
               std::type_identity_t<real> duration,
               EndpointPolicy policy = EndpointPolicy::FixedStepNearest)
    {
        solver.solve(function, duration, policy);
    }

    template<typename Integrator, math::Real real>
    void OdeFixed<Integrator, real>::solve(OdeFunction<real> auto& function, real duration,
                                           StepObserver auto&& accepted, EndpointPolicy policy)
    {
        check_pre_solve(*this);
        const real target = detail::target_time(this->t_, duration);
        const bool exact = policy == EndpointPolicy::Exact;
        while (this->t_ < target)
        {
            if (detail::stop_before_step(this->t_, this->dt_, target, policy))
                break;
            step(function, exact ? std::min(this->dt_, target - this->t_) : this->dt_);
            accepted();
            if (exact && detail::solve_done(this->t_, this->dt_, target))
                break;
        }
    }

    template<typename Integrator, math::Real real>
    void OdeFixed<Integrator, real>::solve(OdeFunction<real> auto& function, real duration,
                                           EndpointPolicy policy)
    {
        solve(function, duration, [] {}, policy);
    }
}
