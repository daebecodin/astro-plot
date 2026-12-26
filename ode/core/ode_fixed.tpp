#pragma once

#include "ode_fixed.h"

#include <algorithm>

namespace astro::ode
{
    namespace detail
    {
        /** When a full step overshoots, Nearest keeps the earlier time on an exact tie. */
        template<math::floating_point real>
        bool stop_before_step(real t, real dt, real target, endpoint_policy policy)
        {
            const real next = t + dt;
            if (next <= target)
                return false;
            const bool before = policy == endpoint_policy::fixed_step_before;
            const bool nearest = policy == endpoint_policy::fixed_step_nearest;
            return before || (nearest && target - t <= next - target);
        }
    }

    /**
     * Validate the next time before touching the state. Advance the clock and counter
     * only after the concrete solver completes its update.
     */
    template<typename Integrator, math::floating_point real>
    void ode_fixed<Integrator, real>::step(ode_function<real> auto& function, real dt)
    {
        check_initialized(this->is_initialized());
        const real next = detail::next_time(this->t_, dt);

        this->integrator().step_(function, dt);
        this->t_ = next;
        this->last_dt_ = dt;
        ++this->nstep_;
        if (should_check_integrity(*this))
            check_sol_integrity(this->get_sol());
    }

    /* https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L182-L206 */
    /** Advance by duration. Only Exact may shorten a step or stop within roundoff. */
    template<typename Integrator, math::floating_point real, ode_function<real> Function>
    void solve(ode_fixed<Integrator, real>& solver, Function& function,
               std::type_identity_t<real> duration,
               endpoint_policy policy = endpoint_policy::fixed_step_nearest)
    {
        solver.solve(function, duration, policy);
    }

    template<typename Integrator, math::floating_point real>
    void ode_fixed<Integrator, real>::solve(ode_function<real> auto& function, real duration,
                                           step_observer auto&& accepted, endpoint_policy policy)
    {
        check_pre_solve(*this);
        const real target = detail::target_time(this->t_, duration);
        const bool exact = policy == endpoint_policy::exact;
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

    template<typename Integrator, math::floating_point real>
    void ode_fixed<Integrator, real>::solve(ode_function<real> auto& function, real duration,
                                           endpoint_policy policy)
    {
        solve(function, duration, [] {}, policy);
    }
}
