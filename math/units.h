#pragma once

#include "astro_time.h"
#include "constants.h"
#include "numerical.h"

#include <stdexcept>
#include <string_view>

namespace astro::unit
{
    /** Unit descriptors use static symbols. Mass scales store GM in m³/s². */
    struct length
    {
        double meters;
        std::string_view symbol;
        constexpr bool operator==(const length&) const = default;
    };

    struct mass
    {
        double gm;
        std::string_view symbol;
        constexpr bool operator==(const mass&) const = default;
    };

    struct time
    {
        double seconds;
        std::string_view symbol;
        constexpr bool operator==(const time&) const = default;
    };

    inline constexpr length meter{1, "m"};
    inline constexpr length kilometer{1000, "km"};
    inline constexpr length au{constants::au, "AU"};
    inline constexpr length parsec{constants::parsec, "pc"};
    inline constexpr length kiloparsec{1e3 * constants::parsec, "kpc"};
    inline constexpr length megaparsec{1e6 * constants::parsec, "Mpc"};

    inline constexpr mass kilogram{constants::G, "kg"};
    inline constexpr mass earth_mass{constants::earth_gm, "Mearth"};
    inline constexpr mass jupiter_mass{constants::jupiter_gm, "Mjup"};
    inline constexpr mass solar_mass{constants::solar_gm, "Msun"};

    inline constexpr time second{1, "s"};
    inline constexpr time minute{duration(minutes(1)).count(), "min"};
    inline constexpr time hour{duration(hours(1)).count(), "h"};
    inline constexpr time day{duration(days(1)).count(), "day"};
    inline constexpr time year{duration(years(1)).count(), "yr"};
    inline constexpr time megayear{year.seconds * 1e6, "Myr"};
    inline constexpr time gigayear{year.seconds * 1e9, "Gyr"};
}

namespace astro
{
    /** Resolve physical inputs once before passing plain numbers to the solver. */
    struct units
    {
        unit::length length = unit::meter;
        unit::mass mass = unit::kilogram;
        unit::time time = unit::second;

        constexpr bool operator==(const units&) const = default;

        static constexpr units si() { return {}; }
        static constexpr units astronomical() { return {unit::au, unit::solar_mass, unit::year}; }
        static constexpr units galactic()
        {
            return {unit::kiloparsec, unit::solar_mass, unit::megayear};
        }

        /** Dimensionless coordinates have no physical duration or mass conversion. */
        static constexpr units normalized(double G = 1)
        {
            check_scale(G);
            return {{1, {}}, {G, {}}, {1, {}}};
        }

        [[nodiscard]] constexpr bool is_normalized() const
        {
            return length.symbol.empty() && mass.symbol.empty() && time.symbol.empty();
        }

        /** G = GM of one mass unit multiplied by T² / L³. */
        [[nodiscard]] constexpr double G() const
        {
            if (is_normalized())
            {
                check_scale(mass.gm);
                return mass.gm;
            }
            require_physical();
            const double L = length.meters;
            const double T = time.seconds;
            const double value = mass.gm * T * T / (L * L * L);
            check_scale(value);
            return value;
        }

        [[nodiscard]] constexpr double convert(duration value) const
        {
            require_physical();
            return value.count() / time.seconds;
        }

        [[nodiscard]] constexpr double convert(double value, unit::length source) const
        {
            require_physical();
            check_scale(source.meters);
            return value * source.meters / length.meters;
        }

        [[nodiscard]] constexpr double convert(double value, unit::mass source) const
        {
            require_physical();
            check_scale(source.gm);
            return value * (source.gm / mass.gm);
        }

    private:
        static constexpr void check_scale(double value)
        {
            if (!numeric::positive_finite(value))
                throw std::invalid_argument("Unit scales and G must be finite and positive");
        }

        constexpr void require_physical() const
        {
            if (length.symbol.empty() || mass.symbol.empty() || time.symbol.empty())
                throw std::invalid_argument("Physical inputs require named units");
            check_scale(length.meters);
            check_scale(time.seconds);
            check_scale(mass.gm);
        }
    };
}
