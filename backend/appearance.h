/** @file
 * Fill in the style settings a dataset leaves open, in the same way for every backend.
 */
#pragma once

#include "data/dataset.h"

namespace plots::detail
{
/// Resolve the stroke width in pixels.
inline float line_width(const style &appearance)
{
    return appearance.width().value_or(style_defaults::width);
}

/// Resolve the stroke pattern.
inline pattern line_pattern(const style &appearance)
{
    return appearance.pattern().value_or(pattern::solid);
}

/// Resolve the marker shape.
inline marker marker_shape(const style &appearance)
{
    return appearance.marker().value_or(marker::circle);
}

/// Resolve the marker radius in pixels.
inline float marker_radius(const style &appearance)
{
    return appearance.marker_size().value_or(style_defaults::marker_size);
}

/// Resolve the stroke opacity.
inline float line_alpha(const style &appearance)
{
    return appearance.opacity().value_or(style_defaults::opacity);
}

/// Resolve marker opacity with the line opacity as fallback.
inline float marker_alpha(const style &appearance)
{
    return appearance.marker_opacity().value_or(line_alpha(appearance));
}

/// Resolve the width of the marker outline, with the stroke width as fallback.
inline float outline_width(const style &appearance)
{
    return appearance.marker_width().value_or(line_width(appearance));
}

/** Which samples carry a marker: every `stride`-th one, beginning at `start`. */
struct marked_samples
{
    int start{}, stride{1};

    bool operator==(const marked_samples &) const = default;
};

/// Read which samples a style marks. Without settings, it marks all of them.
inline marked_samples marker_steps(const style &appearance)
{
    return {appearance.marker_offset().value_or(0), appearance.marker_every().value_or(1)};
}

/// Check whether an item draws a line through its samples.
[[nodiscard]] inline bool has_stroke(const item_style &item)
{
    return item.kind == primitive::line && item.appearance.pattern() != pattern::none;
}

/** Lines without marker settings mark only their newest sample, the current position in an animation. */
[[nodiscard]] inline bool marks_endpoint(const item_style &item)
{
    const auto &ink = item.appearance;
    return item.kind == primitive::line && !ink.marker() && !ink.marker_every() && !ink.marker_offset();
}
} // namespace plots::detail
