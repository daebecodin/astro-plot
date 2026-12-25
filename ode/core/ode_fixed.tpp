#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace ode
{
    namespace detail
    {
        template<math::Real real>
        real next_time(real t, real dt)
        {
            check_timestep(dt);

            // A positive timestep can round away at large simulation times.
            const real next_t = t + dt;
            if (!time_advances(t, next_t))
            {
                throw std::range_error("Timestep must advance time to a finite value");
            }
            return next_t;
        }
    }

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
        check_initialized(this->is_initialized());
        const real next_t = detail::next_time(this->t_, dt);

        this->integrator().step_(function, dt);
        this->t_ = next_t;
        ++this->nstep_;

        if (should_check_integrity(*this))
        {
            check_sol_integrity(this->get_sol());
        }
    }

    namespace detail
    {
        // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode.c#L1010-L1016
        // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode_impl.h#L125
        /// @brief Scale the endpoint tolerance to the clock and configured step.
        template<math::Real real>
        [[nodiscard]] real roundoff_tolerance(real t, real dt) noexcept
        {
            constexpr real safety_factor = real{100};
            constexpr real epsilon = std::numeric_limits<real>::epsilon();
            constexpr real factor = safety_factor * epsilon;

            // Scale before adding so large finite times cannot overflow the sum.
            return factor * std::abs(t) + factor * std::abs(dt);
        }

        // Implemented from: https://github.com/LLNL/sundials/blob/main/src/arkode/arkode.c#L1010-L1016
        /// @brief Require equality if roundoff could hide half a step.
        template<math::Real real>
        [[nodiscard]] bool solve_done(real t, real dt, real tend) noexcept
        {
            const real remaining = std::abs(tend - t);
            const real tolerance = roundoff_tolerance(t, dt);
            const bool exact_match = t == tend;
            const bool tolerance_small = tolerance < dt / real{2};
            return exact_match || (tolerance_small && remaining <= tolerance);
        }

        template<math::Real real>
        real target_time(real t, real duration)
        {
            const bool valid_duration = math::numeric::positive_finite(duration);
            if (!valid_duration)
                throw std::invalid_argument("Invalid value for duration");

            const real tend = t + duration;
            if (!time_advances(t, tend))
                throw std::range_error("Integration target must advance time to a finite value");
            return tend;
        }

        template<math::Real real>
        bool stop_before_step(real t, real dt, real tend, EndpointPolicy policy)
        {
            const real next_t = t + dt;
            if (next_t <= tend)
                return false;
            const bool before = policy == EndpointPolicy::FixedStepBefore;
            const bool nearest = policy == EndpointPolicy::FixedStepNearest;
            return before || (nearest && tend - t <= next_t - tend);
        }
    }

    // Implemented from: https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L192-L206
    // Implemented from: https://github.com/markmbaum/libode/blob/2d8ac5b687f5eac789670eba171b23c88ecbb4e5/src/ode_base.cc#L182-L190
    // Implemented from: https://rebound.hanno-rein.de/ipython_examples/WHFast/
    /**
     * @brief Advance a fixed-step solver by a positive, finite duration.
     * @param solver Initialized solver whose state and clock will advance.
     * @param function Derivative callback, borrowed for the duration of the solve.
     * @param duration Time to advance, converted to the solver's scalar type.
     * @param policy Nearest can take zero steps. Exact can shorten the final step.
     */
    template<typename Integrator, math::Real real, typename Function>
        requires OdeFunction<Function, real>
    void solve_fixed(OdeFixed<Integrator, real>& solver, Function& function,
                     std::type_identity_t<real> duration,
                     EndpointPolicy policy = EndpointPolicy::FixedStepNearest)
    {
        check_pre_solve(solver);
        const real tend = detail::target_time(solver.get_t(), duration);
        const bool exact = policy == EndpointPolicy::Exact;
        while (solver.get_t() < tend && !detail::stop_before_step(solver.get_t(), solver.get_dt(), tend, policy))
        {
            const real dt = exact ? std::min(solver.get_dt(), tend - solver.get_t()) : solver.get_dt();
            solver.step(function, dt);

            // A roundoff tolerance must not stop FixedStepAfter below the target.
            if (exact && detail::solve_done(solver.get_t(), solver.get_dt(), tend))
            {
                break;
            }
        }
    }

    /// @brief Advance by full steps. Zero steps leave even an uninitialized solver untouched.
    template<typename Integrator, math::Real real, typename Function>
        requires OdeFunction<Function, real>
    void solve_steps(OdeFixed<Integrator, real>& solver, Function& function, std::size_t steps)
    {
        if (steps == 0)
            return;

        check_pre_solve(solver);
        for (std::size_t i = 0; i < steps; ++i)
            solver.step(function);
    }

    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::solve_fixed(Function& function, real duration,
                                                 EndpointPolicy policy)
    {
        ode::solve_fixed(*this, function, duration, policy);
    }

    template<typename Integrator, math::Real real>
    template<typename Function>
        requires OdeFunction<Function, real>
    void OdeFixed<Integrator, real>::solve_steps(Function& function, std::size_t steps)
    {
        ode::solve_steps(*this, function, steps);
    }
}
