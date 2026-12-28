/** @file
 * Share viewport, projection and rendering operations between the 2D and 3D backends.
 */
#pragma once

#include "appearance.h"
#include "geometry.h"
#include "plots/implot.h"

#include <imgui.h>

#include <ranges>

namespace plots::detail
{
/** Borrow one visible prefix and its full-resolution scalar colors. */
struct drawing
{
    const figure &fig;
    int index, count;
    ImU32 *colors;
    viewport rect;
    bool clip{true};

    /// Borrow the visible item's coordinate arrays in XYZ order.
    [[nodiscard]] auto coordinates() const
    {
        return fig.lines()[index]->coordinates();
    }
    /// Borrow the native legend identifier for the visible dataset.
    [[nodiscard]] const char *name() const
    {
        return fig.lines()[index]->label.c_str();
    }
    /// Borrow the rendering options for the current item.
    [[nodiscard]] const item_style &settings() const
    {
        return fig.styles()[index];
    }
};

/** Which samples of a dataset are marked: every `stride`-th one, beginning at `start`. */
struct marked_samples
{
    int start{}, stride{1};
};

/** An endpoint marker needs a clock to follow, or a dataset that is a single point. */
[[nodiscard]] inline bool hides_endpoint(const figure &fig, const item_style &item, std::size_t samples)
{
    return marks_endpoint(item) && fig.times().empty() && samples > 1;
}

/// Convert data coordinates to screen pixels using the active 2D or 3D projection.
ImVec2 project(const figure &, double x, double y, double z);
/// Check explicit bounds or the current endpoint tracking window.
bool inside(const figure &, const std::array<double, 3> &point, std::size_t count);
/// Configure each visible coordinate before submitting plot items.
void setup_axes(const figure &, linked_axes &, const config &, bool manual, bool reset);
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

/// Compute finite reference plane extents without changing automatic fitting.
box_bounds data_bounds(const figure &);
/// Draw reference lines or spatial planes within the current view.
void draw_guides(const figure &, const figure_cache &, viewport, std::size_t count);
/// Show the nearest visible sample and connect its tooltip to the projected point.
void draw_overlay(const figure &, const figure_cache &, viewport, std::size_t count);
/// Cache visible annotation anchors while the native plot projection is active.
void project_notes(const figure &fig, std::size_t count, double elapsed, std::vector<projected_note> &output);
/// Render projected annotations in the current pane's clipping rectangle.
void draw_notes(const figure &fig, viewport rect, std::span<const projected_note> labels);
/// Submit the line using its preset pattern and the visible sample prefix.
void draw_stroke(const drawing &item, batch &scratch);
/// Render selected symbols with per-sample overrides and native spatial depth sorting.
void draw_markers(const drawing &item, batch &scratch);
/// Draw the arrows of the time step that begins at entry `first`.
void draw_arrows(const drawing &item, const arrow_field &field, std::size_t first, batch &scratch);
/// Refuse a field in space that ImPlot3D would draw only in part.
void check_arrow_count(const figure &fig);
/// Draw a flat arrow in pixels, for vector fields and their legend entry.
void draw_arrow(ImDrawList &list, ImVec2 tail, ImVec2 tip, float width, ImU32 color);
/// Draw a screen-space symbol shared by planar markers and legend swatches.
void draw_symbol(ImDrawList &list, ImVec2 center, marker shape, const style &appearance, ImU32 color, float radius);
/// Draw a logarithmic color scale with labels in the original scalar units.
void log_bar(const std::string &, double, double, ImVec2, int, const char *);
/// Resolve a legend label for a dataset or reference guide.
std::string_view entry_name(const figure &, std::size_t);
/// Render grouped swatches and apply visibility changes to the associated panes.
void draw_legend(const matrix &layout, std::span<figure_cache> caches, const legend_rows &rows, viewport rect,
                 const legend &, const theme &);
} // namespace plots::detail
