#pragma once

#include <algorithm>
#include <utility>

namespace ode
{
    template<typename Integrator, math::Real real>
    OdeAdaptive<Integrator, real>::OdeAdaptive(std::string name, std::string method, real dt)
        : OdeBase<Integrator, real>(std::move(name), std::move(method), dt)
    {
        /* The default minimum excludes positive subnormal timesteps. */
        check_timestep(*this, dt);
    }

    /** Preserve the current relative tolerance. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_atol(real atol)
    {
        set_tolerances(atol, rtol_);
    }

    /** Preserve the current absolute tolerance. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_rtol(real rtol)
    {
        set_tolerances(atol_, rtol);
    }

    /** Validate both tolerances before modifying either value. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_tolerances(real atol, real rtol)
    {
        math::error::check_tolerances(atol, rtol);
        atol_ = atol;
        rtol_ = rtol;
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_dt_min(real minimum)
    {
        set_dt_bounds(minimum, dt_max_);
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_dt_max(real maximum)
    {
        set_dt_bounds(dt_min_, maximum);
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::set_dt_bounds(real minimum, real maximum)
    {
        check_timestep_bounds(minimum, maximum);
        dt_min_ = minimum;
        dt_max_ = maximum;
        this->dt_ = std::clamp(this->dt_, minimum, maximum);
    }

    template<typename Integrator, math::Real real>
    real OdeAdaptive<Integrator, real>::clamp_timestep(real proposed_dt) const
    {
        check_proposed_timestep(proposed_dt);
        return std::clamp(proposed_dt, dt_min_, dt_max_);
    }

    /** Advance by the attempted dt. The proposal belongs to the following step. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::commit_step(real next_t, real proposed)
    {
        this->integrator().commit_();
        this->t_ = next_t;
        this->dt_ = proposed;
        ++this->nstep_;
        if (should_check_integrity(*this))
            check_sol_integrity(this->get_sol());
    }

    /** Count even the final rejection when no further retry is possible. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::reject_step(real dt, real proposed, std::size_t retries)
    {
        ++nreject_;
        check_retry(dt, proposed, retries, max_retries_);
        this->dt_ = proposed;
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::step(OdeFunction<real> auto& function, real dt)
    {
        check_initialized(this->is_initialized());
        check_timestep(*this, dt);
        advance(function, dt);
    }

    /** The first attempt may be shortened internally to land on the endpoint. */
    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::advance(OdeFunction<real> auto& function, real dt)
    {
        for (std::size_t retries = 0; ; ++retries)
        {
            const real next_t = detail::next_time(this->t_, dt);
            const auto [error, next_dt] = this->integrator().step_(function, dt);

            check_error(error);
            const real proposed = clamp_timestep(next_dt);
            if (accept_step(error))
                return commit_step(next_t, proposed);

            reject_step(dt, proposed, retries);
            dt = proposed;
        }
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::solve(OdeFunction<real> auto& function, real duration)
    {
        check_pre_solve(*this);
        const real target = detail::target_time(this->t_, duration);
        while (this->t_ < target)
        {
            const real start = this->t_;
            advance(function, std::min(this->dt_, target - start));

            /* Scale roundoff by the accepted interval, not the controller's next proposal. */
            if (detail::solve_done(this->t_, this->t_ - start, target))
                break;
        }
    }

    template<typename Integrator, math::Real real, OdeFunction<real> Function>
    void solve(OdeAdaptive<Integrator, real>& solver, Function& function,
               std::type_identity_t<real> duration)
    {
        solver.solve(function, duration);
    }

    template<typename Integrator, math::Real real, OdeFunction<real> Function>
    void solve_steps(OdeAdaptive<Integrator, real>& solver, Function& function, std::size_t steps)
    {
        if (steps == 0)
            return;
        check_pre_solve(solver);
        for (std::size_t i = 0; i < steps; ++i)
            solver.step(function);
    }

    template<typename Integrator, math::Real real>
    void OdeAdaptive<Integrator, real>::solve_steps(OdeFunction<real> auto& function, std::size_t steps)
    {
        ode::solve_steps(*this, function, steps);
    }
}
