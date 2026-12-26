#pragma once

#include "units.h"
#include "numerical.h"

#include <optional>

namespace astro
{
    /** A plain number uses the batch units. A tagged value is converted on insertion. */
    template<typename Unit>
    class quantity
    {
        double value_;
        std::optional<Unit> source_;

    public:
        constexpr quantity(double value = 0) : value_(value) {}
        constexpr quantity(double value, Unit source) : value_(value), source_(source) {}

        template<math::floating_point real>
        [[nodiscard]] constexpr real resolve(const units& scales) const
        {
            const auto result = source_ ? scales.convert(value_, *source_) : value_;
            return numeric::checked_cast<real>(result);
        }
    };

    using length_input = quantity<unit::length>;
    using mass_input = quantity<unit::mass>;

    constexpr length_input au(double n) { return {n, unit::au}; }
    constexpr length_input kilometers(double n) { return {n, unit::kilometer}; }
    constexpr mass_input earth_masses(double n) { return {n, unit::earth_mass}; }
    constexpr mass_input solar_masses(double n) { return {n, unit::solar_mass}; }
    constexpr mass_input jupiter_masses(double n) { return {n, unit::jupiter_mass}; }
}
