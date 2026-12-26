#pragma once

#include <numbers>

namespace astro::constants
{
    /** SI scales. The parsec is exactly 648000 / π astronomical units. */
    inline constexpr double G = 6.67430e-11;
    inline constexpr double au = 149'597'870'700.0;
    inline constexpr double parsec = au * (648'000.0 / std::numbers::pi);

    /** IAU 2015 B3 nominal GM in m³/s². These define mass units, not epoch-specific data. */
    inline constexpr double solar_gm = 1.3271244e20;
    inline constexpr double earth_gm = 3.986004e14;
    inline constexpr double jupiter_gm = 1.2668653e17;
}
