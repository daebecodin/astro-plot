#pragma once

#include "ode_adams_bashforth.h"
#include "ode_rk_4.h"

#include <utility>

namespace ode
{
    template<math::Real real>
    OdeAdamsBashforth<real>::OdeAdamsBashforth(real dt)
        : Base("Adams-Bashforth", "AB4", dt)
    {
    }

    /**
     * RK4 advances one startup step. Only its first stage lies at the start of the
     * interval, so only that slope enters the equally spaced AB4 history.
     */
    template<math::Real real>
    template<typename Function>
    void OdeAdamsBashforth<real>::start(Function& function, real dt)
    {
        OdeRK4<real> starter(dt);
        starter.initialize(this->t_, this->sol_);
        auto rhs = [&, first = true](real t, const State<real>& state, Derivative<real>& out) mutable
        {
            this->evaluate(function, t, state, out);
            if (std::exchange(first, false))
                current_ = out;
        };
        starter.step(rhs);
        trial_ = starter.get_sol();
    }

    /** With three previous slopes available, one new evaluation completes the stencil. */
    template<math::Real real>
    template<typename Function>
    void OdeAdamsBashforth<real>::advance(Function& function, real dt)
    {
        current_.resize(this->get_size());
        this->evaluate(function, this->t_, this->sol_, current_);
        extrapolate(dt);
    }

    /** Apply dt/24 times (55, −59, 37, −9) from the newest slope to the oldest. */
    template<math::Real real>
    void OdeAdamsBashforth<real>::extrapolate(real dt)
    {
        const auto& [previous, two_back, three_back] = history_;
        trial_ = this->sol_;
        const real scale = dt / real{24};
        add_scaled(trial_, current_, real{55} * scale);
        add_scaled(trial_, previous, -real{59} * scale);
        add_scaled(trial_, two_back, real{37} * scale);
        add_scaled(trial_, three_back, -real{9} * scale);
    }

    /** Store the current slope at the front and reuse the oldest buffer next time. */
    template<math::Real real>
    void OdeAdamsBashforth<real>::commit_step(real dt, std::size_t count)
    {
        auto& [previous, two_back, three_back] = history_;
        /* Rotate buffers without copying particle arrays. */
        std::swap(this->sol_, trial_);
        std::swap(three_back, two_back);
        std::swap(two_back, previous);
        std::swap(previous, current_);
        count_ = count;
        spacing_ = dt;
    }

    /** A reset or change in dt requires three new equally spaced startup slopes. */
    template<math::Real real>
    void OdeAdamsBashforth<real>::step_(OdeFunction<real> auto& function, real dt)
    {
        /* Keep the old history intact if a different step length fails. */
        const bool restart = this->get_nstep() == 0 || dt != spacing_;
        const std::size_t available = restart ? 0 : count_;
        const bool starting = available < history_.size();
        if (starting)
            start(function, dt);
        else
            advance(function, dt);
        commit_step(dt, starting ? available + 1 : history_.size());
    }
}
