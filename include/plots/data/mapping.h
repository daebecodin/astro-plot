/** @file
 * Normalize finite scalar samples and expand constant ranges for display.
 */
#pragma once

#include "../config/axis.h"
#include "../detail/range_views.h"
#include "../detail/throw_if.h"

#include <algorithm>
#include <cmath>
#include <concepts>
#include <limits>
#include <memory>
#include <ranges>

namespace plots::detail
{
/** Bounds that contain nothing. Extending them with a value gives a range of just that value. */
inline constexpr limits empty_range{std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};

/** Grow bounds just enough to include a value. */
constexpr void extend(limits &bounds, double value) noexcept
{
    auto &[lower, upper] = bounds;
    lower = std::min(lower, value);
    upper = std::max(upper, value);
}

/** Grow bounds just enough to include another range. */
constexpr void extend(limits &bounds, limits other) noexcept
{
    const auto [lower, upper] = other;
    extend(bounds, lower);
    extend(bounds, upper);
}

/** Grow bounds just enough to include every finite value. Gaps and infinities change nothing. */
inline void extend_finite(limits &bounds, samples values) noexcept
{
    for (const double value : values)
    {
        if (std::isfinite(value))
        {
            extend(bounds, value);
        }
    }
}

/** Find the largest finite value, or 1 if none is positive. The result is safe to divide by. */
inline double largest_or_one(std::ranges::input_range auto &&values)
{
    double largest = 0;
    for (const double value : values)
    {
        /* A comparison with NaN is false, so only infinity needs a test. */
        if (value > largest && std::isfinite(value))
        {
            largest = value;
        }
    }
    return largest > 0 ? largest : 1;
}

/** A group can share one scalar field, including its precomputed extrema. */
struct mapping
{
    series field;
    limits bounds;

    /// Validate a scalar field and cache its minimum and maximum once.
    static std::shared_ptr<const mapping> make(series field)
    {
        return make(std::move(field), [](std::size_t) { return true; });
    }

    /// Validate only the samples that are drawn. An arrow without a direction needs no color.
    static std::shared_ptr<const mapping> make(series field, std::predicate<std::size_t> auto drawn)
    {
        limits bounds = empty_range;
        for (const auto &[i, value] : enumerate(field.values()))
        {
            if (drawn(i))
            {
                throw_if(!std::isfinite(value), "Color samples must be finite and nonempty");
                extend(bounds, value);
            }
        }
        const auto [lower, upper] = bounds;
        throw_if(lower > upper, "Color samples must be finite and nonempty");
        return std::make_shared<const mapping>(std::move(field), bounds);
    }

    /// Require positive samples, as a logarithmic color scale does.
    void check_positive() const
    {
        throw_if(bounds.lower <= 0, "Log axes require finite positive samples");
    }
};

/** Avoid overflow when limits span both ends of the floating-point range. */
inline float normalize(double value, limits range)
{
    const auto [lo, hi] = range;
    if (value <= lo)
    {
        return 0;
    }
    if (value >= hi)
    {
        return 1;
    }
    const double factor = std::isfinite(hi - lo) ? 1 : .5;
    return static_cast<float>((value * factor - lo * factor) / (hi * factor - lo * factor));
}

/** Position of a value between two limits on the selected scale. Logarithmic limits are positive. */
inline float normalize(double value, limits range, scale mode)
{
    if (mode != scale::logarithmic)
    {
        return normalize(value, range);
    }
    const auto [lo, hi] = range;
    return normalize(std::log(value), {std::log(lo), std::log(hi)});
}

/// Widen a range that holds a single value while preserving its scale domain. Other ranges stay the same.
inline limits expand_constant(limits range, bool logarithmic)
{
    const auto [value, upper] = range;
    if (value != upper)
    {
        return range;
    }
    if (logarithmic)
    {
        const auto lo = value / 2, hi = value * 2;
        return {lo > 0 ? lo : value, std::isfinite(hi) ? hi : value};
    }
    constexpr double margin_fraction = .01; /* Small enough that the value still reads as constant. */
    const auto margin = std::max(1., std::abs(value)) * margin_fraction;
    const auto lo = value - margin, hi = value + margin;
    return {std::isfinite(lo) ? lo : value, std::isfinite(hi) ? hi : value};
}
} // namespace plots::detail
