/** @file
 * Domain checks shared by numerical datasets, figure builders and rendering options.
 * These predicates accept plain values so they can also run during constant evaluation.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <functional>
#include <limits>
#include <span>
#include <string_view>

namespace plots::detail
{
/** True for a usable logarithmic coordinate, radius or duration. */
constexpr bool positive(std::floating_point auto value) noexcept
{
    return value > 0 && std::isfinite(value);
}

/** True for a finite size, including a disabled zero-width margin. */
constexpr bool nonnegative(std::floating_point auto value) noexcept
{
    return value >= 0 && std::isfinite(value);
}

/** Opacity and normalized playback positions include both endpoints. */
constexpr bool unit_interval(std::floating_point auto value) noexcept
{
    return value >= 0 && value <= 1;
}

/** Require finite increasing endpoints and optionally a positive domain. */
constexpr bool valid_range(double lo, double hi, bool log) noexcept
{
    return lo < hi && std::isfinite(lo) && std::isfinite(hi) && (!log || lo > 0);
}

/** Preserve irregular spacing while rejecting ties, reversals and nonfinite samples. */
constexpr bool increasing(std::span<const double> values) noexcept
{
    const auto finite = [](double value) { return std::isfinite(value); };
    /* Two neighbors in the wrong order, or equal, are the first pair with left >= right. */
    return std::ranges::all_of(values, finite) &&
           std::ranges::adjacent_find(values, std::ranges::greater_equal{}) == values.end();
}

/**
 * Decide whether two recordings can share one display clock.
 *
 * Independent solvers reach the same epoch by different sums, so their timestamps can differ
 * by roundoff. Samples i match when
 *
 *   |a[i] - b[i]| <= min(8 eps_f max(|a[i]|, |b[i]|), |interval| / 10)
 *
 * where eps_f is the single-precision epsilon, about 1.2e-7, because float recordings are
 * widened to double before plotting. The interval is the local spacing of the first clock.
 * This second bound matters at late epochs, where a relative tolerance alone would accept a
 * visible offset. A single sample has no interval and uses only the first bound.
 *
 * Clocks of different lengths never match, and neither do NaN timestamps. This check is for
 * display only. Numerical comparisons use the stricter analysis::same_epoch().
 */
inline bool same_clock(std::span<const double> first, std::span<const double> second) noexcept
{
    if (first.size() != second.size())
    {
        return false;
    }
    constexpr double roundoff = 8 * std::numeric_limits<float>::epsilon();
    constexpr int interval_divisor = 10; /* Two samples may differ by a tenth of their interval. */
    for (std::size_t i = 0; i < first.size(); ++i)
    {
        double tolerance = roundoff * std::max(std::abs(first[i]), std::abs(second[i]));
        if (first.size() > 1)
        {
            const auto next = std::max(i, 1uz);
            tolerance = std::min(tolerance, std::abs(first[next] - first[next - 1]) / interval_divisor);
        }
        if (!(std::abs(first[i] - second[i]) <= tolerance))
        {
            return false;
        }
    }
    return true;
}

/** An item label doubles as an ImGui ID. Embedded NUL and hidden suffixes change it. */
constexpr bool valid_label(std::string_view label) noexcept
{
    return !label.empty() && !label.contains("##") && !label.contains('\0');
}
} // namespace plots::detail
