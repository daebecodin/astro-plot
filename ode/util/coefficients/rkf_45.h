#pragma once

#include "ode/util/ode_tableau.h"

namespace astro::ode::coefficients
{
    template<math::floating_point real>
    struct rkf45
    {
        static constexpr unsigned lower_order = 4;

        /* Fehlberg's six-stage pair. Divide in the solver's scalar type. */
        static constexpr butcher_tableau<real, 6> tableau{
            .a = {{{},
                   {real{1} / 4},
                   {real{3} / 32, real{9} / 32},
                   {real{1932} / 2197, -real{7200} / 2197, real{7296} / 2197},
                   {real{439} / 216, -8, real{3680} / 513, -real{845} / 4104},
                   {-real{8} / 27, 2, -real{3544} / 2565, real{1859} / 4104, -real{11} / 40}}},
            .b_high = {real{16} / 135, 0, real{6656} / 12825, real{28561} / 56430, -real{9} / 50,
                       real{2} / 55},
            .b_low = {real{25} / 216, 0, real{1408} / 2565, real{2197} / 4104, -real{1} / 5, 0},
            .c = {0, real{1} / 4, real{3} / 8, real{12} / 13, 1, real{1} / 2}};
    };
}
