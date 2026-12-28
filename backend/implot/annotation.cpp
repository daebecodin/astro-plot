/** @file
 * Project and draw time-filtered labels, leader arrows and rotated text.
 */
#include "colors.h"
#include "detail/range_views.h"
#include "drawing.h"

namespace plots::detail
{
namespace
{
/// Check a projected coordinate against any explicit axis limits.
bool in_range(const axis &settings, double value)
{
    if (!settings.range)
    {
        return true;
    }
    const auto &[lo, hi] = *settings.range;
    return lo <= value && value <= hi;
}

/// Draw a leader pointing to the annotation anchor.
void arrow(ImDrawList &list, ImVec2 tip, ImVec2 offset, ImU32 ink)
{
    const auto &[x, y] = tip;
    const auto &[dx, dy] = offset;
    const float length = std::hypot(dx, dy);
    if (length == 0)
    {
        return;
    }
    /* The arrowhead is head_length pixels long and shrinks with a leader shorter than that. */
    constexpr float head_length = 7;
    const float scale = std::min(1.f, head_length / length);
    const auto [left, right] = head_corners(tip, {dx * scale, dy * scale});
    list.AddLine({x + dx, y + dy}, tip, ink);
    list.AddTriangleFilled(tip, left, right, ink);
}

// Extend the box away from the anchor, centering it on axes with no offset.
/// Choose the text edge adjacent to the anchor based on the offset direction.
float edge(float anchor, float delta, float extent)
{
    if (delta == 0)
    {
        return anchor - extent / 2;
    }
    return anchor + delta - (delta < 0 ? extent : 0);
}

/// Render one label and its optional border, background and leader.
void draw_note(ImDrawList &list, const note &label, ImVec2 anchor)
{
    const auto &style = label.appearance;
    const auto &[x, y] = anchor;
    const auto [dx, dy] = style.offset();
    const auto ink = [&](std::optional<rgb> color) {
        auto value = color.transform(rgba).value_or(ImGui::GetStyleColorVec4(ImGuiCol_Text));
        value.w *= style.opacity();
        return ImGui::GetColorU32(value);
    };
    const auto color = ink(style.color());
    const auto size = style.size().value_or(ImGui::GetFontSize());
    auto *font = ImGui::GetFont();
    const auto [width, height] = font->CalcTextSizeA(size, std::numeric_limits<float>::max(), 0, label.text.c_str());
    constexpr float pad = 3;
    const ImVec2 box{width + 2 * pad, height + 2 * pad};
    const auto &[box_width, box_height] = box;
    const float left = edge(x, dx, box_width), top = edge(y, dy, box_height);
    const viewport frame{{left, top}, box};
    const auto lo = frame.origin, hi = frame.end();
    if (style.has_arrow())
    {
        arrow(list, anchor, {dx, dy}, color);
    }
    const int begin = list.VtxBuffer.Size;
    if (style.background())
    {
        list.AddRectFilled(lo, hi, ink(style.background()));
    }
    if (style.border())
    {
        list.AddRect(lo, hi, ink(style.border()));
    }
    list.AddText(font, size, {left + pad, top + pad}, color, label.text.c_str());
    if (style.angle() == 0)
    {
        return;
    }
    const float theta = radians(style.angle());
    const float cosine = std::cos(theta), sine = std::sin(theta);
    const ImVec2 center{x + dx, y + dy};
    for (int i = begin; i < list.VtxBuffer.Size; ++i)
    {
        auto &pos = list.VtxBuffer[i].pos;
        pos = rotate(pos, center, cosine, sine);
    }
}
} // namespace

std::array<double, 3> focus_point(const figure &fig, std::size_t count)
{
    const auto &[index, radius] = *fig.focus();
    const auto [x, y, z] = fig.lines()[index]->coordinates();
    const auto i = latest_sample(count, x.size());
    return {x[i], y[i], fig.spatial() ? z[i] : 0};
}

box_bounds focus_window(const figure &fig, std::size_t count)
{
    const auto &[index, radius] = *fig.focus();
    const auto [x, y, z] = focus_point(fig, count);
    return {around(x, radius), around(y, radius), around(z, radius)};
}

/// Check explicit bounds or the current endpoint tracking window.
bool inside(const figure &fig, const std::array<double, 3> &point, std::size_t count)
{
    const auto &[x, y, z] = point;
    if (!fig.focus())
    {
        return in_range(fig.xaxis(), x) && in_range(fig.yaxis(), y) && (!fig.spatial() || in_range(fig.zaxis(), z));
    }

    const auto &[index, radius] = *fig.focus();
    const auto [center_x, center_y, center_z] = focus_point(fig, count);
    const auto within = [&](double value, double center) { return std::abs(value - center) <= radius; };
    return within(x, center_x) && within(y, center_y) && (!fig.spatial() || within(z, center_z));
}

/// Convert data coordinates to screen pixels using the active 2D or 3D projection.
ImVec2 project(const figure &fig, double x, double y, double z)
{
    return fig.spatial() ? ImPlot3D::PlotToPixels(x, y, z) : ImPlot::PlotToPixels(x, y);
}

/// Cache visible annotation anchors while the native plot projection is active.
void project_notes(const figure &fig, std::size_t count, double elapsed, std::vector<projected_note> &output)
{
    output.clear();
    const auto &notes = fig.annotations();
    output.reserve(notes.size());
    std::optional<double> time;
    if (!fig.times().empty())
    {
        time = fig.time_at(elapsed / fig.duration());
    }
    for (const auto &[i, note] : enumerate(notes))
    {
        if (!note.visible(time) || !inside(fig, note.position, count) || note.appearance.opacity() == 0)
        {
            continue;
        }
        const auto &[x, y, z] = note.position;
        const auto [px, py] = project(fig, x, y, z);
        if (std::isfinite(px) && std::isfinite(py))
        {
            output.push_back({i, px, py});
        }
    }
}

/// Render projected annotations in the current pane's clipping rectangle.
void draw_notes(const figure &fig, viewport rect, std::span<const projected_note> labels)
{
    auto &list = *ImGui::GetWindowDrawList();
    list.PushClipRect(rect.origin, rect.end(), true);
    for (const auto &[index, x, y] : labels)
    {
        if (rect.contains({x, y}))
        {
            draw_note(list, fig.annotations()[index], {x, y});
        }
    }
    list.PopClipRect();
}
} // namespace plots::detail
