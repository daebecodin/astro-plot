#pragma once

#include "ode_gr_15.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace ode
{
    template<math::Real real>
    OdeGR15<real>::OdeGR15(real dt, Controller controller)
        : Base("GR15", "Gauss-Radau 15", dt), controller_(controller)
    {
        /* Float force samples limit the resolution of the seventh difference. */
        this->set_tolerances(0, std::is_same_v<real, float> ? real{1e-3} : real{1e-9});
    }

    /** Translate a(1 + q s) with q = trial dt / accepted dt. The callback supplies a(1).
     * Start cold after reset or a large jump. A retry always uses the last accepted polynomial.
     */
    template<math::Real real>
    void OdeGR15<real>::refine_coefficients(real dt)
    {
        const Wide q = this->nstep_ ? Wide(dt) / previous_dt_ : 0;
        for (std::size_t i = 0; i < coefficients_.size(); ++i)
        {
            const auto& accepted = accepted_[i];
            auto& trial = coefficients_[i];
            auto& predicted = prediction_[i];
            trial.fill(0);
            predicted.fill(0);
            if (q == 0 || q > 4)
                continue;

            Wide power = q;
            for (std::size_t k = 0; k < trial.size(); ++k)
            {
                for (std::size_t j = k; j < accepted.size(); ++j)
                    predicted[k] += Coefficients::binomial[j+1][k+1] * accepted[j];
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
    template<math::Real real>
    void OdeGR15<real>::predict(Wide s)
    {
        const Wide h = s * trial_dt_;
        std::size_t index = 0;
        const auto axis = [&](const auto& r, const auto& v, const auto& a, auto& pos, auto& vel)
        {
            for (std::size_t i = 0; i < r.size(); ++i)
            {
                const auto& b = coefficients_[index++];
                Wide dv = 0, dr = 0;
                for (int k = 6; k >= 0; --k)
                {
                    const Wide term = b[k] / (k + 2);
                    dv = s * (dv + term);
                    dr = s * (dr + term / (k + 3));
                }
                vel[i] = static_cast<real>(v[i] + h * (a[i] + dv));
                pos[i] = static_cast<real>(r[i] + h * (v[i] + h * (a[i] / Wide{2} + dr)));
            }
        };
        const auto& [r, v] = this->sol_;
        auto& [pos, vel] = trial_;
        axis(r.x, v.x, initial_acceleration_.x, pos.x, vel.x);
        axis(r.y, v.y, initial_acceleration_.y, pos.y, vel.y);
        axis(r.z, v.z, initial_acceleration_.z, pos.z, vel.z);
    }

    /** Update b directly with the Newton correction. Its leading term is the divided
     * difference correction, so no separate array of g coefficients is needed.
     */
    template<math::Real real>
    bool OdeGR15<real>::correct(std::size_t node)
    {
        const Wide s = Coefficients::nodes[node];
        const auto& row = Coefficients::correction[node];
        Wide change = 0, scale = 0;
        std::size_t index = 0;
        const auto axis = [&](const auto& start, const auto& sampled)
        {
            for (std::size_t i = 0; i < start.size(); ++i)
            {
                auto& b = coefficients_[index++];
                Wide increment = 0, magnitude = 0;
                for (int k = 6; k >= 0; --k)
                {
                    increment = s * (b[k] + increment);
                    magnitude = s * (std::abs(b[k]) + magnitude);
                }

                const Wide residual = (Wide(sampled[i]) - start[i]) - increment;
                if (!std::isfinite(residual))
                    throw std::domain_error("Non-finite Radau correction");
                change = std::max(change, std::abs(residual));
                /* Near zeros, cancelling terms can dwarf the acceleration itself. */
                scale = std::max(scale, std::abs(Wide(start[i])) + magnitude);
                for (std::size_t k = 0; k < node; ++k)
                    b[k] += residual * row[k];
            }
        };
        const auto& a = initial_acceleration_;
        const auto& f = slope_.dvdt;
        axis(a.x, f.x);
        axis(a.y, f.y);
        axis(a.z, f.z);
        return change <= 16 * std::numeric_limits<real>::epsilon() * scale;
    }

    template<math::Real real>
    void OdeGR15<real>::evaluate_acceleration(OdeFunction<real> auto& function, real t,
                                             const State<real>& state)
    {
        this->evaluate(function, t, state, slope_);
        if (!slope_.valid_size() || slope_.size() != state.size())
            throw std::invalid_argument("State and derivative dimensions must match");
        for (std::size_t i = 0; i < state.size(); ++i)
            if (!math::numeric::finite(slope_.dvdt.at(i)))
                throw std::domain_error("Non-finite Radau acceleration");
    }

    /** The seventh coefficient scales as dt^7. Tolerances refer to acceleration. */
    template<math::Real real>
    auto OdeGR15<real>::global_timestep(real dt) const -> StepResult
    {
        Wide highest = 0, acceleration = 0;
        for (const auto& b : coefficients_)
            highest = std::max(highest, std::abs(b.back()));
        const auto& [x, y, z] = slope_.dvdt;
        for (std::size_t i = 0; i < x.size(); ++i)
            acceleration = std::max({acceleration, std::abs(Wide(x[i])), std::abs(Wide(y[i])),
                                     std::abs(Wide(z[i]))});

        const Wide scale = this->atol_ + this->rtol_ * acceleration;
        if (highest == 0)
            return {0, std::min(dt, std::numeric_limits<real>::max() / 4) * 4};
        if (scale == 0)
            return {2, dt / 2};

        const Wide error = highest / scale;
        const Wide factor = std::clamp(0.9 * std::pow(error, -Wide{1}/7), Wide{0.25}, Wide{4});
        const real limit = std::numeric_limits<real>::max();
        const real next = factor > 1 && dt >= limit / factor ? limit : static_cast<real>(dt * factor);
        return {static_cast<real>(std::min(error, Wide(limit))), next};
    }

    /** PRS23 (Pham, Rein and Spiegel). The fastest body limits the shared timestep.
     * At s = 1 the polynomial derivatives are dt * jerk and dt² * snap, so the
     * timescale below is already divided by dt. No extra force calls are needed.
     */
    template<math::Real real>
    auto OdeGR15<real>::prs23_timestep(real dt) const -> StepResult
    {
        const auto n = this->get_size();
        Wide factor = 4;
        for (std::size_t i = 0; i < n; ++i)
        {
            const auto start = initial_acceleration_.at(i);
            if (start.x == 0 && start.y == 0 && start.z == 0)
                continue;

            std::array<Wide, 3> acceleration{start.x, start.y, start.z};
            std::array<Wide, 3> jerk{}, snap{};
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

            const auto norm = [](const auto& v) { return std::hypot(v[0], v[1], v[2]); };
            const Wide a = norm(acceleration);
            if (a == 0)
                continue;
            const Wide rate = std::hypot(norm(jerk) / a, std::sqrt(norm(snap) / a));
            if (rate == 0)
                continue;

            const Wide epsilon = this->rtol_ + this->atol_ / a;
            const Wide target = std::sqrt(Wide{2}) * std::pow(Coefficients::prs23_scale * epsilon, Wide{1}/7) / rate;
            factor = std::min(factor, target);
        }

        /* PRS23 estimates a timescale, not an embedded error. Retry only when the
         * proposed interval falls below one quarter of the attempted interval.
         */
        const real limit = std::numeric_limits<real>::max();
        const real next = factor > 1 && dt >= limit / factor ? limit : static_cast<real>(dt * factor);
        return {factor < Wide{0.25} ? real{2} : real{0}, next};
    }

    template<math::Real real>
    auto OdeGR15<real>::step_(OdeFunction<real> auto& function, real dt) -> StepResult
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
            for (std::size_t node = 1; node < Coefficients::nodes.size(); ++node)
            {
                const Wide s = Coefficients::nodes[node];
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
                return controller_ == Controller::PRS23 ? prs23_timestep(dt) : global_timestep(dt);
            }
        }
        return {2, dt / 2};
    }

    template<math::Real real>
    void OdeGR15<real>::commit_() noexcept
    {
        std::swap(this->sol_, trial_);
        /* Only a translated prediction has a meaningful residual. A reset or a
         * cold start clears history even when storage is reused for the same bodies.
         */
        const bool warm = this->nstep_ != 0 && Wide(trial_dt_) / previous_dt_ <= 4;
        for (std::size_t i = 0; i < coefficients_.size(); ++i)
            for (std::size_t k = 0; k < coefficients_[i].size(); ++k)
                prediction_error_[i][k] = warm ? coefficients_[i][k] - prediction_[i][k] : 0;
        accepted_.swap(coefficients_);
        previous_dt_ = trial_dt_;
    }
}
