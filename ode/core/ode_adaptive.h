#pragma once

#include "ode_base.h"
#include "math/error.h"

#include <cstddef>
#include <limits>
#include <type_traits>

namespace astro::ode
{
    /** Shared configuration and rejection tracking for adaptive solvers. */
    template<typename Integrator, math::floating_point real = double>
    class ode_adaptive : public ode_base<Integrator, real>
    {
        public:
            /** Local error tolerances. */
            [[nodiscard]] real get_atol() const noexcept { return atol_; }
            [[nodiscard]] real get_rtol() const noexcept { return rtol_; }

            /** Permitted timestep range. */
            [[nodiscard]] real get_dt_min() const noexcept { return dt_min_; }
            [[nodiscard]] real get_dt_max() const noexcept { return dt_max_; }

            /** Rejected attempts and maximum retries per step. */
            [[nodiscard]] std::size_t get_nreject() const noexcept { return nreject_; }
            [[nodiscard]] std::size_t get_max_retries() const noexcept { return max_retries_; }

            /** Tolerances must be finite, nonnegative and not both zero. */
            void set_atol(real atol);
            void set_rtol(real rtol);
            void set_tolerances(real atol, real rtol);

            /** Changing bounds brings the current timestep into the new interval. */
            void set_dt_min(real minimum);
            void set_dt_max(real maximum);
            void set_dt_bounds(real minimum, real maximum);

            /** Zero permits the initial attempt only. */
            void set_max_retries(std::size_t retries) noexcept { max_retries_ = retries; }

            /** Retry rejected candidates until one step is accepted or recovery fails. */
            void step(ode_function<real> auto& function) { step(function, this->dt_); }

            /** Start with a bounded dt. Retries may shrink it and acceptance sets the next dt. */
            void step(ode_function<real> auto& function, real dt);

            /** Advance by duration. Only the final remainder may be smaller than dt_min_. */
            void solve(ode_function<real> auto& function, real duration);

            /** Notify the caller after each accepted step, including a shortened final step. */
            void solve(ode_function<real> auto& function, real duration,
                       step_observer auto&& accepted);

        protected:
            /** The method retains the candidate until commit_() swaps it into sol_. */
            struct step_result
            {
                real error;
                real next_dt;
            };

            ode_adaptive(std::string name, std::string method, real dt);

            /** Limit a controller proposal without changing the current timestep. */
            [[nodiscard]] real clamp_timestep(real proposed_dt) const;

            /* Local error tolerances. */
            real atol_ {real{1e-6}};
            real rtol_ {real{1e-6}};

            /* Permitted timestep range. */
            real dt_min_ {std::numeric_limits<real>::min()};
            real dt_max_ {std::numeric_limits<real>::max()};

            /* Rejection tracking and retry limit. */
            std::size_t nreject_ {};
            std::size_t max_retries_ {100};

        private:
            friend class ode_base<Integrator, real>;
            void reset_rejections() noexcept { nreject_ = 0; }

            void advance(ode_function<real> auto& function, real dt);
            void commit_step(real next_t, real dt, real proposed);
            void reject_step(real dt, real proposed, std::size_t retries);
    };
}

#include "ode_adaptive.tpp"
