/** @file */
#pragma once

#include "math/numerical.h"
#include "ode/core/ode_base.h"
#include <stdexcept>
#include <utility>

namespace ode
{
    template<typename Integrator, math::Real real>
    OdeBase<Integrator, real>::OdeBase(std::string name, std::string method, real dt)
        : name_{std::move(name)}, method_{std::move(method)}, dt_{dt}
    {
        /* Establish the same timestep constraints that set_dt() enforces later. */
        check_timestep(dt);
    }

    namespace detail
    {
        template<math::Real real>
        void check_initial_conditions(real t, const State<real>& initial_state)
        {
            const bool t_finite = math::numeric::finite(t);
            if (!t_finite)
            {
                throw std::invalid_argument("t must be finite");
            }

            /* Check array lengths here. The pre-solve check scans the particle values. */
            const bool initial_valid = valid_size(initial_state);
            if (!initial_valid)
            {
                throw std::invalid_argument("Invalid initial conditions");
            }
        }
    }

    template<typename Integrator, math::Real real>
    void OdeBase<Integrator, real>::initialize(real t, const State<real>& initial_state)
    {
        detail::check_initial_conditions(t, initial_state);

        /*
         * Copy into independent storage first. If allocation fails, the previous
         * solution, time and counters remain intact.
         */
        State<real> temp {initial_state};
        sol_ = std::move(temp);
        t_ = t;
        nstep_ = 0;
        neval_ = 0;
        if constexpr (requires { integrator().reset_rejections(); })
            integrator().reset_rejections();
        initialized_ = true;
    }

    /** Count a derivative evaluation only after the callback returns successfully. */
    template<typename Integrator, math::Real real>
    void OdeBase<Integrator, real>::evaluate(OdeFunction<real> auto& function, real t,
                                             const State<real>& state, Derivative<real>& out)
    {
        function(t, state, out);
        ++neval_;
    }

    /** Check the step interval. Zero disables periodic checks. */
    template<typename Integrator, math::Real real>
    [[nodiscard]] bool should_check_integrity(const OdeBase<Integrator, real>& solver) noexcept
    {
        const std::size_t interval = solver.get_icheck();
        return interval != 0 && solver.get_nstep() % interval == 0;
    }

    /** Validate the starting state and timestep even when periodic checks are off. */
    template<typename Integrator, math::Real real>
    void check_pre_solve(const OdeBase<Integrator, real>& solver)
    {
        check_initialized(solver.is_initialized());
        if (!valid_timestep(solver.get_dt()))
            throw std::logic_error("Invalid value for dt");

        /* Always check the starting state, even when periodic checks are disabled. */
        check_sol_integrity(solver.get_sol());
    }

    /** Adaptive retries remain inside step and never reach the observer. */
    template<typename Integrator, math::Real real>
    void OdeBase<Integrator, real>::solve_steps(OdeFunction<real> auto& function,
                                               std::size_t steps, StepObserver auto&& accepted)
    {
        if (math::numeric::zero(steps))
            return;
        check_pre_solve(*this);
        for (std::size_t i = 0; i < steps; ++i)
        {
            integrator().step(function);
            accepted();
        }
    }

    template<typename Integrator, math::Real real, OdeFunction<real> Function>
    void solve_steps(OdeBase<Integrator, real>& solver, Function& function, std::size_t steps)
    {
        solver.solve_steps(function, steps);
    }
}
