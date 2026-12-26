#pragma once

#include <chrono>
#include <ratio>

namespace astro
{
    /** Floating-point durations preserve fractional steps. One Julian year is 365.25 days. */
    using duration = std::chrono::duration<double>;
    using julian_years = std::chrono::duration<double, std::ratio<31'557'600>>;

    /** Keep physical times distinct from raw simulation values until the system is known. */
    struct time_input
    {
        double value;
        bool physical;

        constexpr time_input(double t) : value(t), physical(false) {}

        template<typename Rep, typename Period>
        constexpr time_input(std::chrono::duration<Rep, Period> t)
            : value(duration(t).count()), physical(true) {}

        bool operator==(const time_input&) const = default;
    };

    [[nodiscard]] constexpr auto seconds(double n) { return duration{n}; }
    [[nodiscard]] constexpr auto minutes(double n) { return n * std::chrono::minutes{1}; }
    [[nodiscard]] constexpr auto hours(double n) { return n * std::chrono::hours{1}; }
    [[nodiscard]] constexpr auto days(double n) { return n * std::chrono::days{1}; }
    [[nodiscard]] constexpr auto years(double n) { return julian_years{n}; }
    [[nodiscard]] constexpr auto megayears(double n) { return years(n * 1e6); }
    [[nodiscard]] constexpr auto gigayears(double n) { return years(n * 1e9); }
}
