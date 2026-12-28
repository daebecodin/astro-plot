/** @file
 * Find the visible sample or arrow nearest to the mouse and show its values.
 */
#include "backend/arrows.h"
#include "colors.h"
#include "detail/range_views.h"
#include "drawing.h"

#include <limits>
#include <optional>
#include <span>

namespace plots::detail
{
namespace
{
/** The sample closest to the pointer and where it appears on the screen. */
struct picked_sample
{
    std::size_t item, index;
    ImVec2 pixel;
};

/// Select which of the first `count` samples are drawn, or nothing when the dataset is invisible.
std::optional<marked_samples> drawn_samples(const figure &fig, std::size_t item, std::size_t count)
{
    const auto &settings = fig.styles()[item];
    if (settings.arrows)
    {
        return std::nullopt; /* Arrows are not samples of a path. */
    }
    const bool stroked = has_stroke(settings) && settings.appearance.opacity() != 0.f;
    return stroked ? marked_samples{} : select_markers(fig, settings, count);
}

/// Borrow the per-sample opacity, empty when every sample shares one.
std::span<const float> sample_opacity(const item_appearance &ink)
{
    const auto *points = ink.points();
    if (!points)
    {
        return {};
    }
    return points->opacity;
}

/** Find the visible sample nearest to the pointer, in projected pixels, across all datasets. */
std::optional<picked_sample> nearest_sample(const figure &fig, const std::vector<bool> &hidden, viewport rect,
                                            std::size_t count, ImVec2 mouse)
{
    double best = std::numeric_limits<double>::infinity();
    std::optional<picked_sample> nearest;
    const auto consider = [&](std::size_t item, std::size_t index, const std::array<double, 3> &point) {
        if (!inside(fig, point, count))
        {
            return;
        }
        const auto [x, y, z] = point;
        const auto pixel = project(fig, x, y, z);
        const double distance = squared_distance(pixel, mouse);
        if (rect.contains(pixel) && distance < best)
        {
            best = distance;
            nearest = {item, index, pixel};
        }
    };
    for (std::size_t item = 0; item < fig.lines().size(); ++item)
    {
        if (const auto &field = fig.styles()[item].arrows; field && !hidden[item])
        {
            each_arrow(*field, latest_sample(count, field->steps()),
                       [&](std::size_t entry, const arrow_ends &ends) { consider(item, entry, ends.tail); });
        }
        const auto visible = count ? count : fig.lines()[item]->x.size();
        const auto selection = hidden[item] ? std::nullopt : drawn_samples(fig, item, visible);
        if (!selection)
        {
            continue;
        }
        const auto &[start, stride] = *selection;
        const auto [x, y, z] = fig.lines()[item]->coordinates();
        const auto opacity = sample_opacity(fig.styles()[item].appearance);
        for (const auto i : strided_indices(start, visible, stride))
        {
            if (opacity.empty() || opacity[i] != 0)
            {
                consider(item, i, {x[i], y[i], fig.spatial() ? z[i] : 0});
            }
        }
    }
    return nearest;
}

/// Write one value with its unit. An empty series, such as the z of a flat plot, has no row.
void tooltip_row(const char *name, const series &data, std::size_t i)
{
    if (!data.empty())
    {
        ImGui::Text("%s = %.8g %s", name, data.values()[i], data.unit().c_str());
    }
}

/// List the time, starting point and vector of one arrow.
void arrow_tooltip(const figure &fig, std::size_t item, std::size_t entry)
{
    if (!ImGui::BeginTooltip())
    {
        return;
    }
    const auto &[name, x, y, z] = *fig.lines()[item];
    const auto &field = *fig.styles()[item].arrows;
    const auto &[u, v, w] = field.vectors();
    ImGui::Text("%s  [%zu]", name.c_str(), entry % field.count());
    if (field.steps() > 1)
    {
        tooltip_row("t", fig.clock(), entry / field.count());
    }
    const auto origin = field.origin(entry);
    tooltip_row("x", x, origin);
    tooltip_row("y", y, origin);
    tooltip_row("z", z, origin);
    tooltip_row("u", u, entry);
    tooltip_row("v", v, entry);
    tooltip_row("w", w, entry);
    ImGui::EndTooltip();
}

/// List the time, coordinates and extra field of one sample.
void sample_tooltip(const figure &fig, std::size_t item, std::size_t sample)
{
    if (!ImGui::BeginTooltip())
    {
        return;
    }
    const auto &[name, x, y, z] = *fig.lines()[item];
    ImGui::Text("%s  [%zu]", name.c_str(), sample);
    tooltip_row("t", fig.clock(), sample);
    tooltip_row("x", x, sample);
    tooltip_row("y", y, sample);
    tooltip_row("z", z, sample);
    if (const auto *extra = fig.styles()[item].appearance.tooltip())
    {
        tooltip_row(extra->name().c_str(), *extra, sample);
    }
    ImGui::EndTooltip();
}
} // namespace

/** Connect the pointer to the nearest visible sample and describe it. */
void draw_overlay(const figure &fig, const figure_cache &cache, viewport rect, std::size_t count)
{
    if (!ImGui::IsWindowHovered() || !ImGui::IsMouseHoveringRect(rect.origin, rect.end()))
    {
        return;
    }
    const auto mouse = ImGui::GetMousePos();
    const auto nearest = nearest_sample(fig, cache.hidden, rect, count, mouse);
    if (!nearest)
    {
        return;
    }
    constexpr float thickness = 1.5f;
    const auto &[item, sample, pixel] = *nearest;
    ImGui::GetWindowDrawList()->AddLine(mouse, pixel, ImGui::GetColorU32(ImGuiCol_SliderGrab), thickness);
    if (fig.styles()[item].arrows)
    {
        arrow_tooltip(fig, item, sample);
        return;
    }
    sample_tooltip(fig, item, sample);
}
} // namespace plots::detail
