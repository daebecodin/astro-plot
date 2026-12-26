#pragma once

#include "ode_gr_15.h"
#include "math/vec3_soa.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace astro::ode
{
    template<math::floating_point real>
    ode_gr15<real>::ode_gr15(real dt, controller controller)
        : base_type("GR15", "Gauss-Radau 15", dt), controller_(controller)
    {
        /* Float force samples limit the resolution of the seventh difference. */
        this->set_tolerances(0, std::is_same_v<real, float> ? real{1e-3} : real{1e-9});
    }

    /** Translate a(1 + q s) with q = trial dt / accepted dt. The callback supplies a(1).
     * Start cold after reset or a large jump. A retry always uses the last accepted polynomial.
     */
    template<math::floating_point real>
    void ode_gr15<real>::refine_coefficients(real dt)
    {
        const wide q = this->nstep_ ? wide(dt) / previous_dt_ : 0;
        for (std::size_t i = 0; i < coefficients_.size(); ++i)
        {
            const auto& accepted = accepted_[i];
            auto& trial = coefficients_[i];
            auto& predicted = prediction_[i];
            trial.fill(0);
            predicted.fill(0);
            if (q == 0 || q > 4)
                continue;

            wide power = q;
            for (std::size_t k = 0; k < trial.size(); ++k)
            {
                for (std::size_t j = k; j < accepted.size(); ++j)
                    predicted[k] += coefficient_type::binomial[j+1][k+1] * accepted[j];
                predicted[k] *= power;
                /* Carry the previous extrapolation error into the initial guess only. */
                trial[k] = predicted[k] + prediction_error_[i][k];
                power *= q;
            }
        }
    }

    /** Integrate a(s) = a0 + b[0] s + ... + b[6] s^7 once for v and twice for r.
     * TODO: Measure long-orbit drift before adding persistent compensated sums.
     */
    template<math::floating_point real>
    void ode_gr15<real>::predict(wide s)
    {
        const wide h = s * trial_dt_;
        std::size_t index = 0;
        const auto axis = [&](const auto& r, const auto& v, const auto& a, auto& pos, auto& vel)
        {
            for (std::size_t i = 0; i < r.size(); ++i)
            {
                const auto& b = coefficients_[index++];
                wide dv = 0, dr = 0;
                for (int k = 6; k >= 0; --k)
                {
                    const wide term = b[k] / (k + 2);
                    dv = s * (dv + term);
                    dr = s * (dr + term / (k + 3));
                }
                vel[i] = static_cast<real>(v[i] + h * (a[i] + dv));
                pos[i] = static_cast<real>(r[i] + h * (v[i] + h * (a[i] / wide{2} + dr)));
            }
        };
        const auto& [r, v] = this->sol_;
        auto& [pos, vel] = trial_;
        math::detail::for_each_axis(axis, r, v, initial_acceleration_, pos, vel);
    }

    /** Update b directly with the Newton correction. Its leading term is the divided
     * difference correction, so no separate array of g coefficients is needed.
     */
    template<math::floating_point real>
    bool ode_gr15<real>::correct(std::size_t node)
    {
        const wide s = coefficient_type::nodes[node];
        const auto& row = coefficient_type::correction[node];
        wide change = 0, scale = 0;
        std::size_t index = 0;
        const auto axis = [&](const auto& start, const auto& sampled)
        {
            for (std::size_t i = 0; i < start.size(); ++i)
            {
                auto& b = coefficients_[index++];
                wide increment = 0, magnitude = 0;
                for (int k = 6; k >= 0; --k)
                {
                    increment = s * (b[k] + increment);
                    magnitude = s * (std::abs(b[k]) + magnitude);
                }

                const wide residual = (wide(sampled[i]) - start[i]) - increment;
                if (!std::isfinite(residual))
                    throw std::domain_error("Non-finite Radau correction");
                change = std::max(change, std::abs(residual));
                /* Near zeros, cancelling terms can dwarf the acceleration itself. */
                scale = std::max(scale, std::abs(wide(start[i])) + magnitude);
                for (std::size_t k = 0; k < node; ++k)
                    b[k] += residual * row[k];
            }
        };
        math::detail::for_each_axis(axis, initial_acceleration_, slope_.dvdt);
        return change <= 16 * std::numeric_limits<real>::epsilon() * scale;
    }

    template<math::floating_point real>
    void ode_gr15<real>::evaluate_acceleration(ode_function<real> auto& function, real t,
                                             const state<real>& state)
    {
        this->evaluate(function, t, state, slope_);
        if (!slope_.valid_size() || slope_.size() != state.size())
            throw std::invalid_argument("State and derivative dimensions must match");
        for (std::size_t i = 0; i < state.size(); ++i)
            if (!numeric::finite(slope_.dvdt.at(i)))
                throw std::domain_error("Non-finite Radau acceleration");
    }

    /** The seventh coefficient scales as dt^7. Tolerances refer to acceleration. */
    template<math::floating_point real>
    auto ode_gr15<real>::global_timestep(real dt) const -> step_result
    {
        wide highest = 0, acceleration = 0;
        for (const auto& b : coefficients_)
            highest = std::max(highest, std::abs(b.back()));
        const auto& [x, y, z] = slope_.dvdt;
        for (std::size_t i = 0; i < x.size(); ++i)
            acceleration = std::max({acceleration, std::abs(wide(x[i])), std::abs(wide(y[i])),
                                     std::abs(wide(z[i]))});

        const wide scale = this->atol_ + this->rtol_ * acceleration;
        if (highest == 0)
            return {0, std::min(dt, std::numeric_limits<real>::max() / 4) * 4};
        if (scale == 0)
            return {2, dt / 2};

        const wide error = highest / scale;
        const wide factor = std::clamp(0.9 * std::pow(error, -wide{1}/7), wide{0.25}, wide{4});
        const real limit = std::numeric_limits<real>::max();
        const real next =
            factor > 1 && dt >= limit / factor ? limit : static_cast<real>(dt * factor);
        return {static_cast<real>(std::min(error, wide(limit))), next};
    }

    /** PRS23 (Pham, Rein and Spiegel). The fastest body limits the shared timestep.
     * At s = 1 the polynomial derivatives are dt * jerk and dt² * snap, so the
     * timescale below is already divided by dt. No extra force calls are needed.
     */
    template<math::floating_point real>
    auto ode_gr15<real>::prs23_timestep(real dt) const -> step_result
    {
        const auto n = this->get_size();
        wide factor = 4;
        for (std::size_t i = 0; i < n; ++i)
        {
            const auto [ax, ay, az] = initial_acceleration_.at(i);
            if (ax == 0 && ay == 0 && az == 0)
                continue;

            std::array<wide, 3> acceleration{ax, ay, az};
            std::array<wide, 3> jerk{}, snap{};
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                const auto& b = coefficients_[axis * n + i];
                for (std::size_t k = 0; k < b.size(); ++k)
                {
                    acceleration[axis] += b[k];
                    jerk[axis] += (k + 1) * b[k];
                    snap[axis] += k * (k + 1) * b[k];
                }
            }

            const auto norm = [](const auto& vector)
            {
                const auto& [x, y, z] = vector;
                return std::hypot(x, y, z);
            };
            const wide a = norm(acceleration);
            if (a == 0)
                continue;
            const wide rate = std::hypot(norm(jerk) / a, std::sqrt(norm(snap) / a));
            if (rate == 0)
                continue;

            const wide epsilon = this->rtol_ + this->atol_ / a;
            const wide target = std::sqrt(wide{2}) *
                                std::pow(coefficient_type::prs23_scale * epsilon, wide{1} / 7) /
                                rate;
            factor = std::min(factor, target);
        }

        /* PRS23 estimates a timescale, not an embedded error. Retry only when the
         * proposed interval falls below one quarter of the attempted interval.
         */
        const real limit = std::numeric_limits<real>::max();
        const real next =
            factor > 1 && dt >= limit / factor ? limit : static_cast<real>(dt * factor);
        return {factor < wide{0.25} ? real{2} : real{0}, next};
    }

    template<math::floating_point real>
    auto ode_gr15<real>::step_(ode_function<real> auto& function, real dt) -> step_result
    {
        const auto n = this->get_size();
        accepted_.resize(3 * n);
        prediction_.resize(3 * n);
        prediction_error_.resize(3 * n);
        coefficients_.resize(3 * n);
        trial_.resize(n);
        slope_.resize(n);
        trial_dt_ = dt;
        evaluate_acceleration(function, this->t_, this->sol_);
        initial_acceleration_ = slope_.dvdt;
        refine_coefficients(dt);

        /* TODO: Track stagnation if force evaluations dominate difficult encounters. */
        for (unsigned sweep = 0; sweep < 12; ++sweep)
        {
            bool converged = true;
            for (std::size_t node = 1; node < coefficient_type::nodes.size(); ++node)
            {
                const wide s = coefficient_type::nodes[node];
                predict(s);
                evaluate_acceleration(function, this->t_ + static_cast<real>(s * dt), trial_);
                if (!correct(node))
                    converged = false;
            }
            if (converged)
            {
                predict(1);
                check_sol_integrity(trial_);
                evaluate_acceleration(function, this->t_ + dt, trial_);
                return controller_ == controller::prs23 ? prs23_timestep(dt) : global_timestep(dt);
            }
        }
        return {2, dt / 2};
    }

    template<math::floating_point real>
    void ode_gr15<real>::commit_() noexcept
    {
        std::swap(this->sol_, trial_);
        /* Only a translated prediction has a meaningful residual. A reset or a
         * cold start clears history even when storage is reused for the same bodies.
         */
        const bool warm = this->nstep_ != 0 && wide(trial_dt_) / previous_dt_ <= 4;
        for (std::size_t i = 0; i < coefficients_.size(); ++i)
            for (std::size_t k = 0; k < coefficients_[i].size(); ++k)
                prediction_error_[i][k] = warm ? coefficients_[i][k] - prediction_[i][k] : 0;
        accepted_.swap(coefficients_);
        previous_dt_ = trial_dt_;
    }
}
