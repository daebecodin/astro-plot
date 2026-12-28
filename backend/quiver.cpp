/** @file
 * Draw the arrows of a vector field on a flat plot and in space.
 */
#include "plots/primitives/quiver.h"
#include "colors.h"
#include "drawing.h"

#include <implot.h>
#include <implot3d.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <stdexcept>

namespace plots::detail
{
namespace
{
/** Length of the head as a share of the whole arrow. */
constexpr float head_share = .35f;

/** What ImPlot3D needs for one arrow: a rectangle for the shaft and four triangles for the head. */
constexpr std::size_t vertices_per_arrow = 4 + 4 * 3;

/** ImPlot3D numbers all vertices of a plot with this type. It silently skips what does not fit. */
constexpr std::size_t max_spatial_arrows = std::numeric_limits<ImDrawIdx>::max() / vertices_per_arrow;

using vector3 = std::array<double, 3>;

/// Move from a point along a direction.
vector3 along(const vector3 &point, const vector3 &direction, double amount)
{
    const auto &[x, y, z] = point;
    const auto &[dx, dy, dz] = direction;
    return {x + amount * dx, y + amount * dy, z + amount * dz};
}

/// Return the vector from one point to another.
vector3 between(const vector3 &from, const vector3 &to)
{
    return along(to, from, -1);
}

vector3 cross(const vector3 &a, const vector3 &b)
{
    const auto &[ax, ay, az] = a;
    const auto &[bx, by, bz] = b;
    return {ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
}

/// Scale a vector to the given length. The vector must not be zero.
vector3 with_length(const vector3 &vector, double length)
{
    const auto &[x, y, z] = vector;
    return along({}, vector, length / std::hypot(x, y, z));
}

/// Find a direction at a right angle to a vector.
vector3 perpendicular(const vector3 &vector)
{
    /* The axis with the smallest component is never parallel to the vector. */
    const auto size = [](double value) { return std::abs(value); };
    vector3 axis{};
    axis[std::ranges::min_element(vector, {}, size) - vector.begin()] = 1;
    return cross(vector, axis);
}

/// Collect the vertices of 3D lines or triangles.
void add_vertex(batch &scratch, const vector3 &point, ImU32 color)
{
    const auto &[x, y, z] = point;
    scratch.x.push_back(x);
    scratch.y.push_back(y);
    scratch.z.push_back(z);
    scratch.colors.push_back(color);
}

/// Add an arrowhead as a pyramid with four sides. It looks like a triangle from every direction.
void add_head(batch &scratch, const arrow_ends &ends, ImU32 color)
{
    const auto &[tail, tip] = ends;
    const auto back = between(tip, tail);
    const auto &[x, y, z] = back;
    const double head = head_share * std::hypot(x, y, z), half_width = head * head_half_width;
    const auto base = along(tip, back, head_share);
    const auto side = with_length(perpendicular(back), half_width);
    const auto other = with_length(cross(back, side), half_width);
    const std::array corners{along(base, side, 1), along(base, other, 1), along(base, side, -1),
                             along(base, other, -1)};
    for (std::size_t i = 0; i < corners.size(); ++i)
    {
        add_vertex(scratch, tip, color);
        add_vertex(scratch, corners[i], color);
        add_vertex(scratch, corners[(i + 1) % corners.size()], color);
    }
}

/// Visit the arrows of one time step with their colors.
void each_arrow(const drawing &item, const arrow_field &field, std::size_t first, auto draw)
{
    const auto &ink = item.settings().appearance;
    const auto base = ImGui::ColorConvertFloat4ToU32(item_color(ink, item.fig.spatial(), item.index, false));
    for (std::size_t entry = first; entry < first + field.count(); ++entry)
    {
        if (const auto ends = field.at(entry))
        {
            draw(*ends, item.colors ? item.colors[entry] : base);
        }
    }
}

/// Fit the space that the arrows need at any time, and register the item without drawing it.
void fit_flat(const drawing &item, const arrow_field &field)
{
    const auto &[x, y, z] = field.extent();
    const std::array xs{x.lower, x.upper}, ys{y.lower, y.upper};
    auto spec = specification<ImPlotSpec>(item.settings().appearance, nullptr, false, item.index);
    spec.LineWeight = 0;
    ImPlot::PlotLine(item.name(), xs.data(), ys.data(), static_cast<int>(xs.size()), spec);
}

void draw_flat(const drawing &item, const arrow_field &field, std::size_t first)
{
    fit_flat(item, field);
    auto &list = *ImGui::GetWindowDrawList();
    const auto &[origin, size] = item.rect;
    const float width = line_width(item.settings().appearance);
    if (item.clip)
    {
        list.PushClipRect(origin, item.rect.end(), true);
    }
    each_arrow(item, field, first, [&](const arrow_ends &ends, ImU32 color) {
        const auto &[tail, tip] = ends;
        draw_arrow(list, ImPlot::PlotToPixels(tail[0], tail[1]), ImPlot::PlotToPixels(tip[0], tip[1]), width, color);
    });
    if (item.clip)
    {
        list.PopClipRect();
    }
}

/// Fit the space that the arrows need at any time, and register the item without drawing it.
void fit_spatial(const drawing &item, const arrow_field &field, ImPlot3DSpec spec)
{
    const auto &[x, y, z] = field.extent();
    const std::array xs{x.lower, x.upper}, ys{y.lower, y.upper}, zs{z.lower, z.upper};
    spec.LineWeight = 0;
    ImPlot3D::PlotLine(item.name(), xs.data(), ys.data(), zs.data(), static_cast<int>(xs.size()), spec);
}

/// Draw shafts and heads through ImPlot3D, which sorts them with the other items by depth.
void draw_spatial(const drawing &item, const arrow_field &field, std::size_t first, batch &scratch)
{
    const auto &ink = item.settings().appearance;
    auto spec = specification<ImPlot3DSpec>(ink, nullptr, false, item.index);
    fit_spatial(item, field, spec);

    const auto vertices = [&] { return static_cast<int>(scratch.x.size()); };
    scratch.clear();
    each_arrow(item, field, first, [&](const arrow_ends &ends, ImU32 color) {
        const auto &[tail, tip] = ends;
        add_vertex(scratch, tail, color);
        add_vertex(scratch, along(tip, between(tip, tail), head_share), color);
    });
    if (scratch.x.empty())
    {
        return;
    }
    /* ImPlot3D reads one color per line, but one per corner of a triangle. */
    for (std::size_t i = 0; i < scratch.colors.size() / 2; ++i)
    {
        scratch.colors[i] = scratch.colors[2 * i];
    }
    spec.LineColors = scratch.colors.data();
    spec.Flags = ImPlot3DLineFlags_Segments | ImPlot3DLineFlags_NoFit;
    ImPlot3D::PlotLine(item.name(), scratch.x.data(), scratch.y.data(), scratch.z.data(), vertices(), spec);

    scratch.clear();
    each_arrow(item, field, first, [&](const arrow_ends &ends, ImU32 color) { add_head(scratch, ends, color); });
    spec.LineColors = nullptr;
    spec.FillColors = scratch.colors.data();
    spec.FillAlpha = 1; /* The opacity is already part of every color. */
    spec.Flags = ImPlot3DTriangleFlags_NoLines | ImPlot3DTriangleFlags_NoMarkers | ImPlot3DTriangleFlags_NoFit;
    ImPlot3D::PlotTriangle(item.name(), scratch.x.data(), scratch.y.data(), scratch.z.data(), vertices(), spec);
}
} // namespace

/// Refuse a field in space that ImPlot3D would draw only in part.
void check_arrow_count(const figure &fig)
{
    std::size_t count = 0;
    for (const auto &item : fig.styles())
    {
        count += item.arrows ? item.arrows->count() : 0;
    }
    if (fig.spatial() && count > max_spatial_arrows)
    {
        throw std::invalid_argument(
            std::format("ImPlot draws up to {} arrows in a 3D figure, not {}", max_spatial_arrows, count));
    }
}

/// Draw a flat arrow in pixels, for vector fields and their legend entry.
void draw_arrow(ImDrawList &list, ImVec2 tail, ImVec2 tip, float width, ImU32 color)
{
    const auto &[x0, y0] = tail;
    const auto &[x1, y1] = tip;
    const ImVec2 back{head_share * (x0 - x1), head_share * (y0 - y1)};
    const auto &[dx, dy] = back;
    if (!std::isfinite(dx) || !std::isfinite(dy) || (dx == 0 && dy == 0))
    {
        return;
    }
    const auto [left, right] = head_corners(tip, back);
    list.AddLine(tail, {x1 + dx, y1 + dy}, color, width);
    list.AddTriangleFilled(tip, left, right, color);
}

/// Draw the arrows of the time step that begins at entry `first`.
void draw_arrows(const drawing &item, const arrow_field &field, std::size_t first, batch &scratch)
{
    if (item.fig.spatial())
    {
        draw_spatial(item, field, first, scratch);
    }
    else
    {
        draw_flat(item, field, first);
    }
}
} // namespace plots::detail
