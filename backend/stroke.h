/** @file
 * Clip and parameterize preset stroke patterns in projected pixel coordinates.
 */
#pragma once

#include "plots/config/axis.h"
#include "plots/config/pattern.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <span>

namespace plots::detail
{
/** Each pair is an ink length followed by a gap, in pixels. */
constexpr std::span<const int> lengths(pattern value)
{
    static constexpr int dashed[]{8, 4}, dotted[]{2, 4}, dashdot[]{8, 4, 2, 4}, dashdotdot[]{8, 4, 2, 4, 2, 4};
    static constexpr int short_dash[]{4, 3}, long_dash[]{14, 5}, dense_dash[]{6, 2}, dense_dot[]{2, 2};
    static constexpr int loose_dash[]{8, 8}, loose_dot[]{2, 8};
    switch (value)
    {
    case pattern::dashed:
        return dashed;
    case pattern::dotted:
        return dotted;
    case pattern::dashdot:
        return dashdot;
    case pattern::dashdotdot:
        return dashdotdot;
    case pattern::short_dash:
        return short_dash;
    case pattern::long_dash:
        return long_dash;
    case pattern::dense_dash:
        return dense_dash;
    case pattern::dense_dot:
        return dense_dot;
    case pattern::loose_dash:
        return loose_dash;
    case pattern::loose_dot:
        return loose_dot;
    default:
        return {};
    }
}

/** Walk a polyline in projected pixels. Skip clipped periods in constant time. */
class stroke
{
  public:
    /// Initialize dash lengths and their total period in screen pixels.
    explicit stroke(pattern value) : value_(value), steps_(lengths(value))
    {
        for (int step : steps_)
        {
            period_ += step;
        }
    }

    /// Restart the dash pattern at a discontinuity.
    void reset()
    {
        phase_ = 0;
    }

    /** Emit normalized intervals along an edge, retaining phase even outside the viewport. */
    void edge(double length, double first, double last, std::invocable<double, double> auto emit)
    {
        if (!std::isfinite(length))
        {
            reset();
            return;
        }
        if (length <= 0 || value_ == pattern::none)
        {
            return;
        }
        if (value_ == pattern::solid)
        {
            if (last > first)
            {
                emit(first, last);
            }
            return;
        }
        if (steps_.empty())
        {
            return;
        }
        double phase = advanced(first * length);
        phase_ = advanced(length);
        if (last <= first)
        {
            return;
        }
        std::size_t step = 0;
        while (phase >= steps_[step])
        {
            phase -= steps_[step++];
        }
        const double visible = (last - first) * length;
        double at = 0;
        while (at < visible)
        {
            const auto end = std::min(visible, at + steps_[step] - phase);
            if (!(end > at))
            {
                break;
            }
            if (step % 2 == 0)
            {
                emit(first + at / length, std::min(last, first + end / length));
            }
            at = end;
            phase = 0;
            step = (step + 1) % steps_.size();
        }
    }

  private:
    /** Phase after a distance. Reducing the distance first keeps precision on very long edges. */
    [[nodiscard]] double advanced(double distance) const
    {
        return std::fmod(phase_ + std::fmod(distance, period_), period_);
    }

    pattern value_;
    std::span<const int> steps_;
    double period_{}, phase_{};
};

/** Parametric clipping keeps large off-screen edges from generating invisible dashes. */
inline bool clip_axis(double start, double end, double lo, double hi, double &first, double &last)
{
    if (start == end)
    {
        return start >= lo && start <= hi;
    }
    const auto crossing = [&](double bound) { return (bound - start) / (end - start); };
    const double a = crossing(lo), b = crossing(hi);
    first = std::max(first, std::min(a, b));
    last = std::min(last, std::max(a, b));
    return first < last;
}

/// Interpolate an edge in the selected axis transform.
inline double interpolate(double a, double b, double t, scale mode)
{
    if (t <= 0)
    {
        return a;
    }
    if (t >= 1)
    {
        return b;
    }
    // Both backends transform symmetric logs with 2 asinh(x/2).
    if (mode == scale::symlog)
    {
        return 2 * std::sinh(std::lerp(std::asinh(a / 2), std::asinh(b / 2), t));
    }
    return mode == scale::logarithmic ? std::exp(std::lerp(std::log(a), std::log(b), t)) : std::lerp(a, b, t);
}
} // namespace plots::detail
