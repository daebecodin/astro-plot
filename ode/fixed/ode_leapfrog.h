#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * @brief Second-order kick–drift–kick Leapfrog for position-dependent forces.
     * @tparam real Floating-point scalar type.
     * @details For \f$\dot{\mathbf r}=\mathbf v\f$ and acceleration independent
     * of velocity, advance one step of length \f$h\f$ using
     * \f[
     * \begin{aligned}
     * \mathbf v_{n+1/2} &= \mathbf v_n + \tfrac{h}{2}\mathbf a(t_n,\mathbf r_n),\\
     * \mathbf r_{n+1} &= \mathbf r_n + h\mathbf v_{n+1/2},\\
     * \mathbf v_{n+1} &= \mathbf v_{n+1/2} + \tfrac{h}{2}\mathbf a(t_n+h,\mathbf r_{n+1}).
     * \end{aligned}
     * \f]
     * Only dvdt is consumed. The second evaluation sees half-step velocities.
     * If either evaluation throws, the solution and clock remain unchanged.
     * Successful evaluations still count toward get_neval().
     */
    template<math::Real real = double>
    class OdeLeapfrog : public OdeFixed<OdeLeapfrog<real>, real>,
                        private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeLeapfrog<real>, real>;
        friend Base;

        public:
            /**
             * @brief Construct a Leapfrog integrator.
             * @param dt Positive, finite timestep.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             */
            explicit OdeLeapfrog(real dt);

        private:
            /// Reuse the previous solution buffer after each successful step.
            State<real> trial_;

            /** @brief Advance the trial state and publish it after the final kick. */
            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt);
    };
}

#include "ode_leapfrog.tpp"
