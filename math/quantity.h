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
        [[nodiscard]] constexpr real resolve(const unit_system& scales) const
        {
            const auto result = source_ ? scales.convert(value_, *source_) : value_;
            return numeric::checked_cast<real>(result);
        }
    };

    using length_input = quantity<units::length>;
    using mass_input = quantity<units::mass>;

    /** Numerical inputs already use the simulation's units. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real resolve(real value, const unit_system&)
    {
        return value;
    }

    /** Plain periods use batch time units. Tagged durations require physical units. */
    template<math::floating_point real>
    [[nodiscard]] constexpr real resolve(time_input input, const unit_system& scales)
    {
        const auto time = input.physical ? scales.convert(duration(input.value)) : input.value;
        return numeric::checked_cast<real>(time);
    }

    /** Convert a tagged quantity before passing its numerical value to the solver. */
    template<math::floating_point real, typename Unit>
    [[nodiscard]] constexpr real resolve(const quantity<Unit>& value, const unit_system& scales)
    {
        return value.template resolve<real>(scales);
    }

    constexpr length_input au(double n) { return {n, units::au}; }
    constexpr length_input kilometers(double n) { return {n, units::kilometer}; }
    constexpr mass_input earth_masses(double n) { return {n, units::earth_mass}; }
    constexpr mass_input solar_masses(double n) { return {n, units::solar_mass}; }
    constexpr mass_input jupiter_masses(double n) { return {n, units::jupiter_mass}; }
}
