/** @file
 * Read the axes of a figure and find the space that its data needs, for every backend.
 */
#pragma once

#include "figure.h"
#include "plots/primitives/quiver.h"

#include <array>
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

/// Check whether an axis has a logarithmic scale.
inline bool is_log(const axis &settings)
{
    return settings.scaling == scale::logarithmic;
}

/// Visit the 2D figures of a matrix. Only their axes can be linked.
inline auto flat_figures(const matrix &layout)
{
    return layout.figures() | std::views::filter([](const figure &fig) { return !fig.spatial(); });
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

/** One range per axis. */
using box_bounds = std::array<limits, 3>;

/// Find the box that reference planes span: the explicit range of each axis, or else the one of the data.
inline box_bounds data_bounds(const figure &fig)
{
    box_bounds result{};
    if (!fig.spatial() || fig.guides().empty())
    {
        return result;
    }
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        const auto &settings = axis_of(fig, i);
        limits bounds = empty_range;
        extend_bounds(bounds, fig, i);
        const auto shown = shown_range(bounds, is_log(settings));
        result[i] = settings.range.value_or(shown.value_or(limits{}));
    }
    return result;
}

/** The four corners of a plane, as one list for each axis. */
using plane_corners = std::array<std::array<double, 4>, 3>;

/// Find the corners of a reference plane, or nothing if the box has no size.
inline std::optional<plane_corners> corners(const guide &plane, const box_bounds &box)
{
    const auto next = (plane.axis + 1) % 3, last = (plane.axis + 2) % 3;
    const auto &[a, b] = box[next];
    const auto &[c, d] = box[last];
    if (a >= b || c >= d)
    {
        return std::nullopt;
    }
    plane_corners result;
    result[plane.axis].fill(plane.value);
    result[next] = {a, b, b, a};
    result[last] = {c, c, d, d};
    return result;
}
} // namespace plots::detail
