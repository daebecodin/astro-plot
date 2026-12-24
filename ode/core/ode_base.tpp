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
        const bool dt_valid = math::numeric::positive_finite(dt);
        if (!(dt_valid))
        {
            throw std::invalid_argument("Timestep must be positive and finite");
        }
    }

    template<typename Integrator, math::Real real>
        void OdeBase<Integrator, real>::initialize(real t, const State<real>& initial_state)
        {
            const bool t_finite = math::numeric::finite(t);
            if (!(t_finite))
            {
                throw std::invalid_argument("t must be finite");
            }

            // Check array lengths here. The pre-solve check scans the particle values.
            const bool initial_valid = initial_state.valid_size();
            if (!(initial_valid))
            {
                throw std::invalid_argument("Invalid initial conditions");
            }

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

    template<typename Integrator, math::Real real>
        bool OdeBase<Integrator, real>::should_check_integrity() const noexcept
        {
            const bool enabled = icheck_ != 0;

            // When icheck_ is zero, && short-circuits before evaluating the modulo.
            return enabled &&  nstep_ % icheck_ == 0;
        }

    template<typename Integrator, math::Real real>
        void OdeBase<Integrator, real>::check_sol_integrity() const
        {

            // size() counts positions, so verify that all six arrays share that length
            // before using the same particle index for position and velocity.
            const bool sol_valid = sol_.valid_size();
            if (!sol_valid)
            {
                throw std::logic_error("Invalid solution");
            }

                for (std::size_t i = 0; i < sol_.size(); ++i)
                {
                    const auto pos = sol_.pos.at(i);
                    const auto vel = sol_.vel.at(i);

                    const bool pos_valid = (math::numeric::finite(pos));
                    const bool vel_valid = (math::numeric::finite(vel));
                    if (!pos_valid || !vel_valid)
                    {
                        throw std::runtime_error("Position and Velocity storage invalid");
                    }
                }
        }

    template<typename Integrator, math::Real real>
        void OdeBase<Integrator, real>::check_pre_solve() const
        {
            if (!initialized_)
            {
                throw std::logic_error("Uninitialized state");
            }

            const bool dt_valid = math::numeric::positive_finite(dt_);
            if (!dt_valid)
            {
                throw std::logic_error("Invalid value for dt");
            }

            // Always validate the starting state, even when periodic checks are disabled.
            check_sol_integrity();
        }

    template<typename Integrator, math::Real real>
        void OdeBase<Integrator, real>::check_pre_solve(real duration) const
        {
            check_pre_solve();

            const bool duration_valid = math::numeric::positive_finite(duration);
            if (!duration_valid)
            {
                throw std::invalid_argument("Invalid value for duration");
            }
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
