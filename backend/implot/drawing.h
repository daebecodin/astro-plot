/** @file
 * Share viewport, projection and rendering operations between the 2D and 3D backends.
 */
#pragma once

#include "backend/appearance.h"
#include "backend/bounds.h"
#include "geometry.h"
#include "playback.h"

#include <imgui.h>
#include <implot.h>
#include <implot3d.h>

namespace plots::detail
{
/** Borrow one visible prefix and its full-resolution scalar colors. */
struct drawing
{
    const figure &fig;
    int index, count;
    ImU32 *colors;
    viewport rect;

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

/** Draw a line on a flat plot. It takes a z as well, so that code for both dimensions makes one call. */
inline void plot_line(const drawing &item, const double *x, const double *y, const double *, int count,
                      const ImPlotSpec &spec)
{
    ImPlot::PlotLine(item.name(), x, y, count, spec);
}

/** Draw a line in space. */
inline void plot_line(const drawing &item, const double *x, const double *y, const double *z, int count,
                      const ImPlot3DSpec &spec)
{
    ImPlot3D::PlotLine(item.name(), x, y, z, count, spec);
}

/// Find the newest visible point of the dataset that the view follows. On a flat plot, its z is 0.
std::array<double, 3> focus_point(const figure &, std::size_t count);
/// Find the part of every axis that shows the surroundings of this point.
box_bounds focus_window(const figure &, std::size_t count);
/// Convert data coordinates to screen pixels using the active 2D or 3D projection.
ImVec2 project(const figure &, double x, double y, double z);
/// Check explicit bounds or the current endpoint tracking window.
bool inside(const figure &, const std::array<double, 3> &point, std::size_t count);
/// Configure each visible coordinate before submitting plot items.
void setup_axes(const figure &, linked_axes &, bool manual, bool reset);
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
/// Select which of the first `count` samples show a marker, or nothing if none of them does.
std::optional<marked_samples> select_markers(const figure &fig, const item_style &item, std::size_t count);
/// Render selected symbols with per-sample overrides and native spatial depth sorting.
void draw_markers(const drawing &item, batch &scratch);
/// Draw the arrows of one time step.
void draw_arrows(const drawing &item, const arrow_field &field, std::size_t step, batch &scratch);
/// Refuse a 3D figure that ImPlot3D would draw only in part.
void check_capacity(const figure &fig);
/// Draw a flat arrow in pixels, for vector fields and their legend entry.
void draw_arrow(ImDrawList &list, ImVec2 tail, ImVec2 tip, float width, ImU32 color);
/// Draw a screen-space symbol shared by planar markers and legend swatches.
void draw_symbol(ImDrawList &list, ImVec2 center, marker shape, const style &appearance, ImU32 color, float radius);
/// Draw the scale of the mapped colors, using the figure's number format.
void draw_colorbar(const figure &fig, const std::string &label, limits range, ImVec2 size, ImPlotColormap map);
/// Resolve a legend label for a dataset or reference guide.
std::string_view entry_name(const figure &, std::size_t);
/// Render grouped swatches and apply visibility changes to the associated panes.
void draw_legend(const matrix &layout, std::span<figure_cache> caches, const legend_rows &rows, viewport rect,
                 const legend &, const theme &);
} // namespace plots::detail
