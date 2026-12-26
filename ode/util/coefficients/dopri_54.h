#pragma once

#include "ode/util/ode_tableau.h"

namespace astro::ode::coefficients
{
    template<math::floating_point real>
    struct dopri54
    {
        static constexpr unsigned lower_order = 4;

        /* The seventh stage is evaluated at the fifth-order endpoint. */
        static constexpr std::array<real, 7> endpoint_ {
            real{35}/384, 0, real{500}/1113, real{125}/192, -real{2187}/6784, real{11}/84, 0
        };

        static constexpr butcher_tableau<real, 7> tableau {
            .a = {{
                {},
                {real{1}/5},
                {real{3}/40, real{9}/40},
                {real{44}/45, -real{56}/15, real{32}/9},
                {real{19372}/6561, -real{25360}/2187, real{64448}/6561, -real{212}/729},
                {real{9017}/3168, -real{355}/33, real{46732}/5247, real{49}/176, -real{5103}/18656},
                endpoint_
            }},
            .b_high = endpoint_,
            .b_low = {real{5179}/57600, 0, real{7571}/16695, real{393}/640,
                      -real{92097}/339200, real{187}/2100, real{1}/40},
            .c = {0, real{1}/5, real{3}/10, real{4}/5, real{8}/9, 1, 1}
        };
    };
}
