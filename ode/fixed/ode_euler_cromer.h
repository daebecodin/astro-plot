#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * @brief First-order, velocity-first Euler–Cromer integrator.
     * @details For mechanical systems with \f$\dot{\mathbf r}=\mathbf v\f$,
     * evaluate acceleration once at the start of the step, then apply
     * \f[
     * \mathbf v_{n+1}=\mathbf v_n+h\mathbf a_n,\qquad
     * \mathbf r_{n+1}=\mathbf r_n+h\mathbf v_{n+1}.
     * \f]
     * The drift uses the updated velocity directly, so the initial drdt is unused.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeEulerCromer : public OdeFixed<OdeEulerCromer<real>, real>,
                           private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeEulerCromer<real>, real>;
        friend Base;

        public:
            /**
             * @brief Construct an Euler–Cromer integrator.
             * @param dt Positive, finite timestep.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             */
            explicit OdeEulerCromer(real dt);

        private:
            /** @brief Kick velocity, then drift position using the new velocity. */
            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt);
    };
}

#include "ode_euler_cromer.tpp"
