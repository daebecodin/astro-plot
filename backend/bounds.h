/** @file
 * Read the axes of a figure and find the space that its data needs, for every backend.
 */
#pragma once

#include "figure.h"
#include "plots/primitives/quiver.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <ranges>

namespace plots::detail
{
/// Count the axes of a figure.
inline int axis_count(const figure &fig)
{
    return fig.spatial() ? 3 : 2;
}

/// Borrow the x, y or z axis, for dimension 0, 1 or 2.
inline const axis &axis_of(const figure &fig, std::size_t dimension)
{
    return dimension == 0 ? fig.xaxis() : dimension == 1 ? fig.yaxis() : fig.zaxis();
}

/** Accumulate one coordinate across datasets and panes, ignoring gaps and infinities. */
inline void extend_bounds(limits &bounds, const figure &fig, std::size_t dimension)
{
    for (const auto &[item, settings] : std::views::zip(fig.lines(), fig.styles()))
    {
        if (settings.arrows)
        {
            extend(bounds, settings.arrows->extent()[dimension]);
            continue;
        }
        for (const auto coords = item->coordinates(); double value : coords[dimension])
        {
            if (std::isfinite(value))
            {
                extend(bounds, value);
            }
        }
    }
}

/// Turn accumulated bounds into a range to show, or nothing if no sample was finite.
inline std::optional<limits> shown_range(limits bounds, bool logarithmic)
{
    const auto [lower, upper] = bounds;
    return lower > upper ? std::nullopt : std::optional(expand_constant(bounds, logarithmic));
}
} // namespace plots::detail
