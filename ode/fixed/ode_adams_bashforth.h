#pragma once

#include "ode/core/ode_fixed.h"

#include <array>
#include <cstddef>

namespace ode
{
    /**
     * AB4 uses three RK4 startup steps, then one evaluation per equally spaced step.
     * y_next = y + h(55 fₙ − 59 fₙ₋₁ + 37 fₙ₋₂ − 9 fₙ₋₃) / 24.
     * Reset or a step change restarts RK4. Reset after changing the force model or its parameters.
     */
    template<math::Real real = double>
    class OdeAdamsBashforth : public OdeFixed<OdeAdamsBashforth<real>, real>
    {
        using Base = OdeFixed<OdeAdamsBashforth<real>, real>;
        friend Base;

        public:
            /** Require a positive, finite timestep. */
            explicit OdeAdamsBashforth(real dt);

        private:
            template<typename Function>
            void start(Function& function, real dt);
            template<typename Function>
            void advance(Function& function, real dt);
            void extrapolate(real dt);
            void commit_step(real dt, std::size_t count);

            std::array<Derivative<real>, 3> history_; /**< Previous slopes, newest first. */
            std::size_t count_ {0}; /**< Number of usable slopes in history_. */
            real spacing_ {0}; /**< Step length used to build history_. */
            Derivative<real> current_; /**< Slope at the start of this step. */
            State<real> trial_; /**< Candidate solution before the step succeeds. */

            /** Advance one step and retain its initial slope only on success. */
            void step_(OdeFunction<real> auto& function, real dt);
    };
}

#include "ode_adams_bashforth.tpp"
