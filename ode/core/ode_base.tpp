#pragma once

#include "math/numerical.h"
#include "ode/core/ode_base.h"
#include <stdexcept>
#include <utility>

namespace ode
{
    template<typename Derived, math::Real real>
        OdeBase<Derived, real>::OdeBase(std::string name, std::string method, real dt)
        : name_{std::move(name)}, method_{std::move(method)}, dt_{dt} 
    {
        const bool dt_valid = math::numeric::positive_finite(dt);
        if (!(dt_valid))
        {
            throw std::invalid_argument("Timestep must be positive and finite");
        }
    }

    template<typename Derived, math::Real real>
        void OdeBase<Derived, real>::initialize(real t, const State<real>& initial_state)
        {
            const bool t_finite = math::numeric::finite(t);
            if (!(t_finite))
            {
                throw std::invalid_argument("t must be finite");
            }

            const bool initial_valid = initial_state.valid_size();
            if (!(initial_valid))
            {
                throw std::invalid_argument("Invalid initial conditions");
            }

            // Copy before moving the state to preserve the previous state if allocation fails
            State<real> temp {initial_state};
            sol_ = std::move(temp);
            t_ = t;
            nstep_ = 0;
            neval_ = 0;
            initialized_ = true;
        }

    template<typename Derived, math::Real real>
        void OdeBase<Derived, real>::reset(real t, const State<real>& initial_state)
        {
            initialize(t, initial_state);
        }

    template<typename Derived, math::Real real>
        bool OdeBase<Derived, real>::should_check_integrity() const noexcept
        {
            const bool enabled = icheck_ != 0;

            return enabled &&  nstep_ % icheck_ == 0;
        }

    template<typename Derived, math::Real real>
        void OdeBase<Derived, real>::check_sol_integrity() const
        {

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
                    if (!(pos_valid || vel_valid))
                    {
                        throw std::runtime_error("Position and Velocity storage invalid");
                    }
                }
        }

    template<typename Derived, math::Real real>
        void OdeBase<Derived, real>::check_pre_solve(real duration) const
        {
            if (!initialized_)
            {
                throw std::logic_error("Uninitialized state");
            }

            if (!(math::numeric::positive_finite(duration)))
            {
                throw std::invalid_argument("Invalid value for duration");
            }

            if (!(math::numeric::positive_finite(dt_)))
            {
                throw std::logic_error("Invalid value for dt");
            }

            check_sol_integrity();

        }


}
