#pragma once

#include "ode/util/ode_tableau.h"

#include <type_traits>

namespace astro::ode::coefficients
{
    template<math::floating_point real>
    struct vern65
    {
        static constexpr unsigned lower_order = 5;

        /* Opposing weights above 170 amplify rounding in single precision. */
        using weight = std::common_type_t<real, double>;

        /* J. Verner, RKV65.IIIXb.Efficient.00000144617.081204.
         * Stage nine evaluates the sixth-order endpoint for the lower estimate.
         */
        static constexpr std::array<weight, 9> endpoint_ {
            weight{0.03438957868357036009279L}, 0, 0, weight{0.2582624555633503404660L},
            weight{0.4209371189673537150643L}, weight{4.405396469669310170149L},
            -weight{176.4831190242986576152L}, weight{172.3641334014150730294L}, 0
        };

        static constexpr butcher_tableau<weight, 9> tableau {
            .a = {{
                {},
                {weight{0.06L}},
                {weight{0.01923996296296296296296L}, weight{0.07669337037037037037037L}},
                {weight{0.035975L}, 0, weight{0.107925L}},
                {weight{1.318683415233148260920L}, 0, -weight{5.042058063628562225428L},
                 weight{4.220674648395413964508L}},
                {-weight{41.87259166432751461804L}, 0, weight{159.4325621631374917700L},
                 -weight{122.1192135650100309203L}, weight{5.531743066200053768253L}},
                {-weight{54.43015693531650433251L}, 0, weight{207.0672513650184644274L},
                 -weight{158.6108137845899991829L}, weight{6.991816585950242321993L},
                 -weight{0.01859723106220323397765L}},
                {-weight{54.66374178728197680241L}, 0, weight{207.9528062553893734516L},
                 -weight{159.2889574744995071509L}, weight{7.018743740796944434698L},
                 -weight{0.01833878590504572306473L}, -weight{0.0005119484997882099077875L}},
                endpoint_
            }},
            .b_high = endpoint_,
            .b_low = {weight{0.04909967648382489730907L}, 0, 0, weight{0.2251112229516524153401L},
                      weight{0.4694682253029562039432L}, weight{0.8065792249988867707634L}, 0,
                      -weight{0.6071194891777959797673L}, weight{0.05686113944047569241148L}},
            .c = {0, weight{0.06L}, weight{1439}/15000, weight{0.1439L}, weight{0.4973L},
                  weight{0.9725L}, weight{0.9995L}, 1, 1}
        };
    };
}
