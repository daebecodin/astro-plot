#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * @brief Classical fourth-order Runge–Kutta method. It combines four stage derivatives per step.
     * @tparam real Floating-point scalar type.
     * @details Each stage evaluates both position and velocity derivatives.
     * For step length \f$h\f$, the update is
     * \f[
     * y_{n+1}=y_n+\frac{h}{6}(k_1+2k_2+2k_3+k_4).
     * \f]
     * If an evaluation throws, the solution and time remain unchanged.
     * Successful evaluations still count toward get_neval().
     */
    template<math::Real real = double>
    class OdeRK4 : public OdeFixed<OdeRK4<real>, real>,
                   private OdeRK<real, 4>,
                   private OdeERK<real>
    {
        using Base = OdeFixed<OdeRK4<real>, real>;
        friend Base;

        public:
            /**
             * @brief Construct a classical RK4 integrator.
             * @param dt Positive, finite timestep.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             */
            explicit OdeRK4(real dt);

        private:
            template<typename Function>
            void stage(Function& function, const Derivative<real>& previous, real offset, Derivative<real>& next);
            void combine(real dt);

            /// Evaluate four stages and publish the weighted solution.
            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt);
    };
}

#include "ode_rk_4.tpp"
