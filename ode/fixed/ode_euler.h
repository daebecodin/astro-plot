#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /**
     * @brief First-order explicit Forward Euler integrator.
     * @details One evaluation at the start of each step advances every particle.
     * \f[
     * \mathbf{r}_{n+1}=\mathbf{r}_n+h\mathbf{v}_n,\qquad
     * \mathbf{v}_{n+1}=\mathbf{v}_n+h\mathbf{a}_n.
     * \f]
     * For smooth solutions the local error is \f$O(h^2)\f$ and the global error
     * over a fixed time interval is \f$O(h)\f$.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeEuler : public OdeFixed<OdeEuler<real>, real>,
                     private OdeRK<real, 1>
    {
        using Base = OdeFixed<OdeEuler<real>, real>;

        friend Base;

        public:
            /**
             * @brief Construct a Forward Euler integrator before loading initial conditions.
             * @param dt Positive, finite timestep.
             * @throws std::invalid_argument If dt is non-positive or non-finite.
             */
            explicit OdeEuler(real dt);

        private:
            /**
             * @brief Advance the solution using Forward Euler.
             * @param function Callable providing the derivatives.
             * @param dt Numerical timestep.
             */
            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt);
    };
}

#include "ode_euler.tpp"
