#pragma once

#include <stdexcept>
#include <utility>

namespace nbody
{
    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    Simulation<real, Solver>::Simulation(std::shared_ptr<const System<real>> system, Solver solver,
                                         std::type_identity_t<real> t0)
        : system_(std::move(system)), solver_(std::move(solver)),
          initial_time_(t0), initial_dt_(solver_.get_dt())
    {
        if (!system_)
            throw std::invalid_argument("Simulation requires a system");
        solver_.initialize(initial_time_, system_->initial_state());
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    void Simulation<real, Solver>::reset()
    {
        solver_.reset(initial_time_, system_->initial_state());
        solver_.set_dt(initial_dt_);
    }
}
