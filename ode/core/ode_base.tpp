/**
 * @file ode_base.tpp
 * @brief Template definitions for solver initialization, validation and CRTP access.
 *
 * ode_base.h includes this file so each translation unit can instantiate
 * OdeBase for its concrete integrator and floating-point type.
 */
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
        // Establish the same timestep constraints that set_dt() enforces later.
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

            // Check array lengths here. The pre-solve check scans the particle values.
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

            // Copy into independent storage first. If allocation fails, the previous
            // solution, time and counters remain intact.
            State<real> temp {initial_state};
            sol_ = std::move(temp);
            t_ = t;
            nstep_ = 0;
            neval_ = 0;
            initialized_ = true;
        }

    template<typename Integrator, math::Real real>
        void OdeBase<Integrator, real>::reset(real t, const State<real>& initial_state)
        {
            // Reuse initialization to clear both counters while keeping the solver settings.
            initialize(t, initial_state);
        }

    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeBase<Integrator, real>::evaluate(Function& function, real t,
                                             const State<real>& state, Derivative<real>& out)
    {
        function(t, state, out);
        ++neval_;
    }

    /// @brief Check the step interval. Zero disables periodic checks.
    template<typename Integrator, math::Real real>
    [[nodiscard]] bool should_check_integrity(const OdeBase<Integrator, real>& solver) noexcept
    {
        const std::size_t interval = solver.get_icheck();
        return interval != 0 && solver.get_nstep() % interval == 0;
    }

    /**
     * @brief Validate the initial state and configured timestep before integration.
     * @throws std::logic_error If the solver is uninitialized or its configuration is invalid.
     * @throws std::runtime_error If a coordinate is non-finite.
     */
    template<typename Integrator, math::Real real>
    void check_pre_solve(const OdeBase<Integrator, real>& solver)
    {
        check_initialized(solver.is_initialized());
        if (!valid_timestep(solver.get_dt()))
            throw std::logic_error("Invalid value for dt");

        // Always check the starting state, even when periodic checks are disabled.
        check_sol_integrity(solver.get_sol());
    }

    template<typename Integrator, math::Real real>
        Integrator& OdeBase<Integrator, real>::integrator() noexcept
        {
            // In CRTP, *this is the base subobject of the concrete Integrator.
            // The cast recovers a reference to that solver without a runtime type check.
            return static_cast<Integrator&>(*this);
        }

    template<typename Integrator, math::Real real>
        const Integrator& OdeBase<Integrator, real>::integrator() const noexcept
        {
            // Preserve the caller's read-only access when downcasting from const OdeBase.
            return static_cast<const Integrator&>(*this);
        }


}
