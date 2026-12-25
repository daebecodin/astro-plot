#pragma once

#include "ode/core/ode_adaptive.h"
#include "ode/util/coefficients/gr_15.h"

#include <array>
#include <type_traits>
#include <vector>

namespace ode
{
    /** Fifteenth-order Gauss–Radau for r' = v, v' = a(t, r, v).
     * The callback supplies acceleration in dvdt. The solver integrates it twice.
     */
    template<math::Real real = double>
    class OdeGR15 : public OdeAdaptive<OdeGR15<real>, real>
    {
        using Base = OdeAdaptive<OdeGR15<real>, real>;
        friend Base;

        public:
            /** PRS23 resolves individual dynamical timescales. Global tracks the highest coefficient. */
            enum class Controller { PRS23, Global };

            explicit OdeGR15(real dt, Controller controller = Controller::PRS23);
            [[nodiscard]] Controller get_controller() const noexcept { return controller_; }
            void set_controller(Controller controller) noexcept { controller_ = controller; }

        private:
            /* Divided differences amplify rounding. Keep the polynomial at least double. */
            using Wide = std::common_type_t<real, double>;
            using Coefficients = coefficients::GR15<Wide>;
            using Polynomial = std::array<Wide, 7>;
            using typename Base::StepResult;

            /* Each axis occupies one contiguous block of particle polynomials. */
            Controller controller_;
            std::vector<Polynomial> accepted_;
            std::vector<Polynomial> prediction_;
            std::vector<Polynomial> prediction_error_;
            std::vector<Polynomial> coefficients_;
            State<real> trial_;
            Derivative<real> slope_;
            Vec3SoA<real> initial_acceleration_;
            real previous_dt_{};
            real trial_dt_{};

            void refine_coefficients(real dt);
            void predict(Wide s);
            bool correct(std::size_t node);
            void evaluate_acceleration(OdeFunction<real> auto& function, real t, const State<real>& state);
            StepResult global_timestep(real dt) const;
            StepResult prs23_timestep(real dt) const;
            StepResult step_(OdeFunction<real> auto& function, real dt);
            void commit_() noexcept;
    };
}

#include "ode_gr_15.tpp"
