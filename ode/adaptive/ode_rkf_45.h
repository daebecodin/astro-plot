#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * @brief Fehlberg 4(5) embedded Runge–Kutta pair for adaptive integration.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeRKF45 : public OdeEmbedded<OdeRKF45<real>, real>,
                     private OdeRK<real, 6>,
                     private OdeERK<real>
    {
    };
}

#include "ode_rkf_45.tpp"
