/** @file
 * Text at a point of the plot, optionally only during a part of the playback.
 */
#pragma once

#include "../config/text_style.h"
#include "../detail/throw_if.h"

#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <utility>

namespace plots
{
/**
 * Text at a point, for annotate(). While a figure plays, `from` and `until` limit when it is visible, in the
 * units of the recorded time.
 *
 *   fig.annotate({.text = "Closest approach", .x = 1, .y = 2, .until = 5});
 */
template <int dimensions>
    requires(dimensions == 2 || dimensions == 3)
struct note;

template <> struct note<2>
{
    std::string text{};
    std::optional<double> x{}, y{};
    std::optional<double> from{}, until{};
    text_style style{};
};

template <> struct note<3>
{
    std::string text{};
    std::optional<double> x{}, y{}, z{};
    std::optional<double> from{}, until{};
    text_style style{};
};

namespace detail
{
/** A checked note of either dimension, as a figure stores it. */
struct anchored_text
{
    std::array<double, 3> position;
    std::string text;
    text_style appearance;
    std::optional<double> start{}, end{};

    /// Check whether the playhead falls in the inclusive visibility interval.
    [[nodiscard]] constexpr bool visible(std::optional<double> time) const noexcept
    {
        return !time || ((!start || *time >= *start) && (!end || *time <= *end));
    }

    /// Reject nonpositive or nonfinite coordinates before enabling logarithmic scaling.
    void check_positive(std::size_t axis) const
    {
        throw_if(position[axis] <= 0, "Log axes require positive annotation coordinates");
    }
};

/// Check a note and store it in the same form for both dimensions.
template <int dimensions> anchored_text anchor(note<dimensions> from)
{
    const auto coordinate = [](std::optional<double> value) {
        throw_if(!value || !std::isfinite(*value), "A note needs finite coordinates, such as .x = 1 and .y = 2");
        return *value;
    };
    const auto finite = [](std::optional<double> time) { return !time || std::isfinite(*time); };
    std::array<double, 3> position{coordinate(from.x), coordinate(from.y), 0};
    if constexpr (dimensions == 3)
    {
        position[2] = coordinate(from.z);
    }
    throw_if(from.text.empty() || from.text.contains('\0'), "A note needs text without null characters");
    throw_if(!finite(from.from) || !finite(from.until) || (from.from && from.until && *from.from > *from.until),
             "Expected a finite .from at or before a finite .until");
    from.style.validate();
    return {position, std::move(from.text), from.style, from.from, from.until};
}
} // namespace detail
} // namespace plots
