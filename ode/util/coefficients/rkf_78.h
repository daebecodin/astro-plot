#pragma once

#include "ode/util/ode_tableau.h"

namespace astro::ode::coefficients
{
    template<math::floating_point real>
    struct rkf78
    {
        static constexpr unsigned lower_order = 7;

        /** Fehlberg 7(8). Stages 12 and 13 revisit the start and end times with new states. */
        static constexpr butcher_tableau<real, 13> tableau {
            .a = {{
                {},
                {real{2}/27},
                {real{1}/36, real{1}/12},
                {real{1}/24, 0, real{1}/8},
                {real{5}/12, 0, -real{25}/16, real{25}/16},
                {real{1}/20, 0, 0, real{1}/4, real{1}/5},
                {-real{25}/108, 0, 0, real{125}/108, -real{65}/27, real{125}/54},
                {real{31}/300, 0, 0, 0, real{61}/225, -real{2}/9, real{13}/900},
                {2, 0, 0, -real{53}/6, real{704}/45, -real{107}/9, real{67}/90, 3},
                {-real{91}/108, 0, 0, real{23}/108, -real{976}/135, real{311}/54,
                 -real{19}/60, real{17}/6, -real{1}/12},
                {real{2383}/4100, 0, 0, -real{341}/164, real{4496}/1025, -real{301}/82,
                 real{2133}/4100, real{45}/82, real{45}/164, real{18}/41},
                {real{3}/205, 0, 0, 0, 0, -real{6}/41, -real{3}/205, -real{3}/41,
                 real{3}/41, real{6}/41},
                {-real{1777}/4100, 0, 0, -real{341}/164, real{4496}/1025, -real{289}/82,
                 real{2193}/4100, real{51}/82, real{33}/164, real{12}/41, 0, 1}
            }},
            .b_high = {0, 0, 0, 0, 0, real{34}/105, real{9}/35, real{9}/35,
                       real{9}/280, real{9}/280, 0, real{41}/840, real{41}/840},
            .b_low = {real{41}/840, 0, 0, 0, 0, real{34}/105, real{9}/35, real{9}/35,
                      real{9}/280, real{9}/280, real{41}/840, 0, 0},
            .c = {0, real{2}/27, real{1}/9, real{1}/6, real{5}/12, real{1}/2, real{5}/6,
                  real{1}/6, real{2}/3, real{1}/3, 1, 0, 1}
        };
    };
}
