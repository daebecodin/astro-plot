#pragma once

#include "ode/core/ode_embedded.h"
#include "ode/util/ode_rk.h"
#include "ode/util/ode_erk.h"

namespace ode
{
    /**
     * @brief Verner 6(5) embedded Runge–Kutta pair. It compares sixth- and fifth-order approximations to estimate local error.
     * @tparam real Floating-point scalar type.
     */
    template<math::Real real = double>
    class OdeVern65 : public OdeEmbedded<OdeVern65<real>, real>,
                      private OdeRK<real, 9>,
                      private OdeERK<real>
    {
    };
}

#include "ode_vern_65.tpp"
