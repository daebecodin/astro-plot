#pragma once

#include "ode/core/ode_fixed.h"
#include "ode/util/ode_rk.h"

namespace ode
{
    /** @brief Forward Euler method. It advances the solution using the derivative at the start of the step. */
    template<math::Real real = double>
    class OdeEuler : public OdeFixed<OdeEuler<real>, real>, private OdeRK
    {
        friend class OdeFixed<OdeEuler<real>, real>;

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
