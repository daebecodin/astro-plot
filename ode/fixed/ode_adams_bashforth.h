#pragma once

#include "ode/core/ode_fixed.h"

#include <array>
#include <cstddef>

namespace ode
{
    /**
     * @brief Fourth-order Adams–Bashforth method for equally spaced samples.
     * @tparam real Floating-point scalar type.
     * @details Three RK4 steps supply the previous slopes. Subsequent steps use
     * one new evaluation and the update
     * \f[
     * y_{n+1}=y_n+\frac{h}{24}(55f_n-59f_{n-1}+37f_{n-2}-9f_{n-3}).
     * \f]
     * Initialization, reset and changes in step length restart RK4 startup.
     * Reset the solver when changing the force model or its parameters.
     */
    template<math::Real real = double>
    class OdeAdamsBashforth : public OdeFixed<OdeAdamsBashforth<real>, real>
    {
        using Base = OdeFixed<OdeAdamsBashforth<real>, real>;
        friend Base;

        public:
            /**
             * @brief Construct an AB4 integrator.
             * @param dt Positive, finite timestep.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             */
            explicit OdeAdamsBashforth(real dt);

        private:
            template<typename Function>
            void start(Function& function, real dt);
            template<typename Function>
            void advance(Function& function, real dt);
            void extrapolate(real dt);
            void commit_step(real dt, std::size_t count);

            std::array<Derivative<real>, 3> history_; ///< Previous slopes, newest first.
            std::size_t count_ {0}; ///< Number of usable slopes in history_.
            real spacing_ {0}; ///< Step length used to build history_.
            Derivative<real> current_; ///< Slope at the start of this step.
            State<real> trial_; ///< Candidate solution before the step succeeds.

            /// Advance one step and retain its initial slope only on success.
            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt);
    };
}

#include "ode_adams_bashforth.tpp"
