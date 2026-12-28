/** @file
 * Draw reference lines on flat plots and reference planes in space.
 */
#include "backend/stroke.h"
#include "colors.h"
#include "detail/range_views.h"
#include "drawing.h"

namespace plots::detail
{
/** Freeze plane extents once for axes without explicit bounds. Never feed them into fitting. */
box_bounds data_bounds(const figure &fig)
{
    box_bounds result{};
    if (!fig.spatial() || fig.guides().empty())
    {
        return result;
    }
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        const auto &display = axis_of(fig, i);
        if (display.range)
        {
            result[i] = *display.range;
            continue;
        }
        limits bounds = empty_range;
        extend_bounds(bounds, fig, i);
        result[i] = shown_range(bounds, display.scaling == scale::logarithmic).value_or(limits{});
    }
    return result;
}

namespace
{
/// Draw a constant-coordinate plane across the two remaining axis extents.
void plane(const guide &guide, const box_bounds &bounds)
{
    std::array<std::array<double, 4>, 3> coordinates;
    const auto &[a, b] = bounds[(guide.axis + 1) % 3];
    const auto &[c, d] = bounds[(guide.axis + 2) % 3];
    if (a >= b || c >= d)
    {
        return;
    }
    coordinates[guide.axis].fill(guide.value);
    coordinates[(guide.axis + 1) % 3] = {a, b, b, a};
    coordinates[(guide.axis + 2) % 3] = {c, c, d, d};
    const auto &[x, y, z] = coordinates;
    ImPlot3DSpec spec;
    spec.FillColor = rgba(guide.appearance.color().value_or(gray));
    spec.FillAlpha = guide.appearance.opacity().value_or(style_defaults::plane_opacity);
    spec.Flags =
        ImPlot3DQuadFlags_NoLines | ImPlot3DQuadFlags_NoMarkers | ImPlot3DQuadFlags_NoFit | ImPlot3DQuadFlags_NoLegend;
    ImPlot3D::PlotQuad("##plane", x.data(), y.data(), z.data(), 4, spec);
}

/** Place a label just inside the start of its line, moving it only as needed to stay visible. */
ImVec2 label_position(viewport rect, ImVec2 line, ImVec2 text, bool horizontal)
{
    constexpr float along = 4, above = 2; /* Gaps in pixels beside and above the line. */
    const auto &[left, top] = rect.origin;
    const auto &[x, y] = line;
    const auto &[width, height] = text;
    if (horizontal)
    {
        return {left + along, std::max(top + above, y - height - above)};
    }
    return {std::min(x + along, left + rect.size.x - width - along), top + along};
}

/// Clip a horizontal or vertical reference to the planar viewport.
void reference_line(const guide &guide, viewport rect)
{
    const auto &ink = guide.appearance;
    const auto &[origin, size] = rect;
    const auto &[left, top] = origin;
    const auto &[w, h] = size;
    const auto [xs, ys] = ImPlot::GetPlotLimits();
    const auto [x0, x1] = xs;
    const auto [y0, y1] = ys;
    const bool horizontal = guide.axis == 1;
    if (horizontal ? guide.value < y0 || guide.value > y1 : guide.value < x0 || guide.value > x1)
    {
        return;
    }
    const auto [x, y] = ImPlot::PlotToPixels(horizontal ? x0 : guide.value, horizontal ? guide.value : y0);
    const auto color = with_alpha(packed(ink.color().value_or(gray)), line_alpha(ink));
    auto &list = *ImPlot::GetPlotDrawList();
    stroke path(line_pattern(ink));
    const auto point = [&](double t) {
        return horizontal ? ImVec2{left + float(t) * w, y} : ImVec2{x, top + float(t) * h};
    };
    const float thickness = line_width(ink);
    path.edge(horizontal ? w : h, 0, 1,
              [&](double a, double b) { list.AddLine(point(a), point(b), color, thickness); });
    if (!guide.label.empty())
    {
        const auto position = label_position(rect, {x, y}, ImGui::CalcTextSize(guide.label.c_str()), horizontal);
        list.AddText(position, color, guide.label.c_str());
    }
}
} // namespace

/// Draw reference lines or spatial planes within the current view.
void draw_guides(const figure &fig, const figure_cache &cache, viewport rect, std::size_t count)
{
    const auto bounds = fig.focus() ? focus_window(fig, count) : cache.extent;
    if (!fig.spatial())
    {
        ImPlot::PushPlotClipRect();
    }
    for (const auto &[i, guide] : enumerate(fig.guides()))
    {
        if (cache.hidden[fig.lines().size() + i])
        {
            continue;
        }
        if (fig.spatial())
        {
            plane(guide, bounds);
        }
        else
        {
            reference_line(guide, rect);
        }
    }
    if (!fig.spatial())
    {
        ImPlot::PopPlotClipRect();
    }
}
} // namespace plots::detail
