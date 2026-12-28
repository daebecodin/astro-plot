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

/** Lines without marker settings mark only their newest sample, the current position in an animation. */
[[nodiscard]] inline bool marks_endpoint(const item_style &item)
{
    const auto &ink = item.appearance;
    return item.kind == primitive::line && !ink.marker() && !ink.marker_every() && !ink.marker_offset();
}
} // namespace plots::detail
