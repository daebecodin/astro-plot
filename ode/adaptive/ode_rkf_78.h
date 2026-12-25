#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * @brief Fehlberg 7(8) embedded Runge–Kutta pair for high-order adaptive integration.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeRKF78 : public OdeEmbedded<OdeRKF78<real>, real>,
                     private OdeRK<real, 13>,
                     private OdeERK<real>
    {
    };
}

#include "ode_rkf_78.tpp"
