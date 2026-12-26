#pragma once

#include "math/concepts.h"

#include <vector>

namespace astro::analysis
{
    /** Each values[i] belongs to times[i]. Both arrays outlive the source trajectory. */
    template<math::floating_point real, typename Value = real>
    struct time_series
    {
        std::vector<real> times;
        std::vector<Value> values;
    };
}
