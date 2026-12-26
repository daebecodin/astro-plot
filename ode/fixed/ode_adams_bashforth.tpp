#pragma once

#include "ode_adams_bashforth.h"
#include "ode_rk_4.h"
#include "ode/util/coefficients/adams_bashforth.h"

#include <utility>

namespace astro::ode
{
    template<math::floating_point real>
    ode_adams_bashforth<real>::ode_adams_bashforth(real dt)
        : base_type("Adams-Bashforth", "AB4", dt)
    {
    }

    /**
     * RK4 advances one startup step. Only its first stage lies at the start of the
     * interval, so only that slope enters the equally spaced AB4 history.
     */
    template<math::floating_point real>
    template<typename Function>
    void ode_adams_bashforth<real>::start(Function& function, real dt)
    {
        ode_rk4<real> starter(dt);
        starter.initialize(this->t_, this->sol_);
        auto rhs =
            [&, first = true](real t, const state<real>& state, derivative<real>& out) mutable
        {
            this->evaluate(function, t, state, out);
            if (std::exchange(first, false))
                current_ = out;
        };
        starter.step(rhs);
        trial_ = starter.get_sol();
    }

    /** With three previous slopes available, one new evaluation completes the stencil. */
    template<math::floating_point real>
    template<typename Function>
    void ode_adams_bashforth<real>::advance(Function& function, real dt)
    {
        current_.resize(this->get_size());
        this->evaluate(function, this->t_, this->sol_, current_);
        extrapolate(dt);
    }

    /** Apply the four weights from the newest slope to the oldest. */
    template<math::floating_point real>
    void ode_adams_bashforth<real>::extrapolate(real dt)
    {
        using coefficient_type = coefficients::adams_bashforth4<real>;
        constexpr auto& w = coefficient_type::weights;
        const real scale = dt / coefficient_type::divisor;
        const auto& [previous, two_back, three_back] = history_;

        trial_ = this->sol_;
        add_scaled(trial_, current_, w[0] * scale);
        add_scaled(trial_, previous, w[1] * scale);
        add_scaled(trial_, two_back, w[2] * scale);
        add_scaled(trial_, three_back, w[3] * scale);
    }

    /** Store the current slope at the front and reuse the oldest buffer next time. */
    template<math::floating_point real>
    void ode_adams_bashforth<real>::commit_step(real dt, std::size_t count)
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
    template<math::floating_point real>
    void ode_adams_bashforth<real>::step_(ode_function<real> auto& function, real dt)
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
