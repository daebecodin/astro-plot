#pragma once

#include "ode/core/ode_adaptive.h"
#include "ode/util/coefficients/gr_15.h"

#include <array>
#include <type_traits>
#include <vector>

namespace astro::ode
{
    /** Fifteenth-order Gauss–Radau for r' = v, v' = a(t, r, v).
     * The callback supplies acceleration in dvdt. The solver integrates it twice.
     */
    template<math::floating_point real = double>
    class ode_gr15 : public ode_adaptive<ode_gr15<real>, real>
    {
        using base_type = ode_adaptive<ode_gr15<real>, real>;
        friend base_type;

        public:
            /** PRS23 resolves individual dynamical timescales. Global tracks the highest coefficient. */
            enum class controller { prs23, global };

            explicit ode_gr15(real dt, controller controller = controller::prs23);
            [[nodiscard]] controller get_controller() const noexcept { return controller_; }
            void set_controller(controller controller) noexcept { controller_ = controller; }

        private:
            /* Divided differences amplify rounding. Keep the polynomial at least double. */
            using wide = std::common_type_t<real, double>;
            using coefficient_type = coefficients::gr15<wide>;
            using polynomial = std::array<wide, 7>;
            using typename base_type::step_result;

            /* Each axis occupies one contiguous block of particle polynomials. */
            controller controller_;
            std::vector<polynomial> accepted_;
            std::vector<polynomial> prediction_;
            std::vector<polynomial> prediction_error_;
            std::vector<polynomial> coefficients_;
            state<real> trial_;
            derivative<real> slope_;
            vec3_soa<real> initial_acceleration_;
            real previous_dt_{};
            real trial_dt_{};

            void refine_coefficients(real dt);
            void predict(wide s);
            bool correct(std::size_t node);
            void evaluate_acceleration(ode_function<real> auto& function, real t,
                                       const state<real>& state);
            step_result global_timestep(real dt) const;
            step_result prs23_timestep(real dt) const;
            step_result step_(ode_function<real> auto& function, real dt);
            void commit_() noexcept;
    };
}

#include "ode_gr_15.tpp"
