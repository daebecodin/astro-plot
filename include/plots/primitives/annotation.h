/** @file
 * Attach styled text to Cartesian coordinates and optional playback intervals.
 */
#pragma once

#include "../config/text_style.h"
#include "../detail/throw_if.h"
#include <string>
#include <utility>

namespace plots
{
namespace detail
{
/** Dimension-independent storage after insertion into a figure. */
struct note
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
} // namespace detail

/** A reusable label anchored in data coordinates, optionally limited to a time interval. */
template <int dimensions>
    requires(dimensions == 2 || dimensions == 3)
class annotation
{
  public:
    /// Attach nonempty text and optional styling to a finite coordinate.
    annotation(double x, double y, std::string text, text_style appearance = {})
        requires(dimensions == 2)
        : annotation({x, y, 0}, std::move(text), appearance)
    {
    }

    /// Attach nonempty text and optional styling to a finite coordinate.
    annotation(double x, double y, double z, std::string text, text_style appearance = {})
        requires(dimensions == 3)
        : annotation({x, y, z}, std::move(text), appearance)
    {
    }

    /** Include the starting timestamp, in the units of the playback series. */
    annotation &from(double time)
    {
        detail::throw_if(!std::isfinite(time) || (note_.end && time > *note_.end),
                         "Expected a finite start at or before the end");
        note_.start = time;
        return *this;
    }

    /** Include the ending timestamp, in the units of the playback series. */
    annotation &until(double time)
    {
        detail::throw_if(!std::isfinite(time) || (note_.start && time < *note_.start),
                         "Expected a finite end at or after the start");
        note_.end = time;
        return *this;
    }

    /// Access the stored annotation and its display settings.
    [[nodiscard]] const detail::note &data() const & noexcept
    {
        return note_;
    }
    /// Access the stored annotation and its display settings.
    [[nodiscard]] detail::note data() && noexcept
    {
        return std::move(note_);
    }

  private:
    /// Attach nonempty text and optional styling to a finite coordinate.
    annotation(std::array<double, 3> coordinates, std::string label, text_style style)
        : note_{coordinates, std::move(label), style}
    {
        const auto &[x, y, z] = note_.position;
        const bool finite = std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
        detail::throw_if(!finite || note_.text.empty() || note_.text.contains('\0'),
                         "Expected finite coordinates and nonempty annotation text without nulls");
    }

    detail::note note_;
};

/// Deduce two dimensions from the coordinate arguments.
annotation(double, double, std::string, text_style = {}) -> annotation<2>;
/// Deduce three dimensions from the coordinate arguments.
annotation(double, double, double, std::string, text_style = {}) -> annotation<3>;
} // namespace plots
