/** @file
 * Draw the scale of the mapped colors next to a plot, on a linear or a logarithmic scale.
 */
#include "backend/stroke.h"
#include "drawing.h"

#include <algorithm>
#include <cstdio>
#include <format>

namespace plots::detail
{
namespace
{
/** Layout of a logarithmic colorbar. Lengths are multiples of the font size. */
struct log_bar_layout
{
    static constexpr float ramp_top = 2;     /**< Space above the ramp, which holds the label. */
    static constexpr float margins = 3;      /**< Total height kept free above and below the ramp. */
    static constexpr float text_left = 1.3f; /**< Numbers start just right of the ramp. */
    static constexpr float text_top = 1.5f;  /**< Half a line above ramp_top, so each number is centered. */
    static constexpr float text_gap = 2;     /**< Smallest distance between two numbers. */
    static constexpr int max_steps = 5;      /**< Most intervals between the numbers. */
    static constexpr int bands = 128;        /**< Enough strips for the ramp to look continuous. */
    static constexpr int max_text = 48;      /**< Longest number, in characters. */
};

/** Label the original values on an evenly spaced log-domain ramp. */
void log_bar(const std::string &label, double lo, double hi, ImVec2 size, int map, const char *fmt)
{
    const viewport rect{ImGui::GetCursorScreenPos(), size};
    const auto &[x, y] = rect.origin;
    const auto font = ImGui::GetFontSize();
    using layout = log_bar_layout;
    const float height = size.y - layout::margins * font;
    auto &list = *ImGui::GetWindowDrawList();
    list.PushClipRect(rect.origin, rect.end(), true);
    const auto ink = ImGui::GetColorU32(ImGuiCol_Text);
    list.AddText({x, y}, ink, label.c_str());
    if (height > 0)
    {
        const auto paint = [&](float t) { return ImGui::ColorConvertFloat4ToU32(ImPlot::SampleColormap(t, map)); };
        const auto ramp = [&](float t) { return y + layout::ramp_top * font + t * height; };
        for (int i = 0; i < layout::bands; ++i)
        {
            const float t = float(i) / layout::bands, u = float(i + 1) / layout::bands;
            const auto a = paint(1 - t), b = paint(1 - u);
            list.AddRectFilledMultiColor({x, ramp(t)}, {x + font, ramp(u)}, a, a, b, b);
        }
        const int steps = std::clamp(int(height / (layout::text_gap * font)), 1, layout::max_steps);
        for (int i = 0; i <= steps; ++i)
        {
            const float t = float(i) / steps;
            char value[layout::max_text];
            std::snprintf(value, sizeof(value), fmt, interpolate(hi, lo, t, scale::logarithmic));
            list.AddText({x + layout::text_left * font, y + layout::text_top * font + t * height}, ink, value);
        }
    }
    list.PopClipRect();
    ImGui::Dummy(size);
}
} // namespace

/// Draw the scale of the mapped colors, using the figure's number format.
void draw_colorbar(const figure &fig, const std::string &label, limits range, ImVec2 size, ImPlotColormap map)
{
    const auto [lo, hi] = range;
    const auto numbers = fig.color_format();
    /* ImPlot takes a printf format, such as "%.3e". */
    const auto format = std::format("%.{}{}", numbers.precision, numbers.specifier());
    ImGui::PushID("colorbar");
    if (fig.log_colors())
    {
        log_bar(label, lo, hi, size, map, format.c_str());
    }
    else
    {
        ImPlot::ColormapScale(label.c_str(), lo, hi, size, format.c_str(), 0, map);
    }
    ImGui::PopID();
}
} // namespace plots::detail
