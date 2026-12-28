/** @file
 * Refuse 3D figures that ImPlot3D would draw only in part.
 *
 * ImPlot3D numbers the vertices of a plot with 16 bits. What does not fit is skipped without a word.
 */
#include "backend/appearance.h"
#include "drawing.h"

#include <algorithm>
#include <format>
#include <limits>
#include <ranges>
#include <stdexcept>

namespace plots::detail
{
namespace
{
constexpr std::size_t capacity = std::numeric_limits<ImDrawIdx>::max();
constexpr std::size_t vertices_per_segment = 4; /**< Every piece of a line is a rectangle. */
constexpr std::size_t vertices_per_arrow = vertices_per_segment + 4 * 3; /**< The shaft and four triangles. */

/** The vertices of one marker. Shapes made of strokes have no inside. */
struct marker_size
{
    std::size_t fill, outline;
};

/// Count the vertices of a marker as ImPlot3D draws it.
constexpr marker_size vertices(marker shape)
{
    constexpr auto edges = [](std::size_t count) { return count * vertices_per_segment; };
    switch (shape)
    {
    case marker::none:
        return {0, 0};
    case marker::square:
    case marker::diamond:
        return {4, edges(4)};
    case marker::up:
    case marker::down:
    case marker::left:
    case marker::right:
        return {3, edges(3)};
    /* The next three are fans with a center, and their first corner is stored twice. */
    case marker::star:
        return {12, edges(10)};
    case marker::pentagon:
        return {7, edges(5)};
    case marker::hexagon:
        return {8, edges(6)};
    case marker::asterisk:
        return {0, edges(3)};
    case marker::plus:
    case marker::cross:
        return {0, edges(2)};
    case marker::vertical:
    case marker::horizontal:
        return {0, edges(1)};
    default:
        return {10, edges(10)}; /* A circle has ten corners. */
    }
}

/// Count the samples that carry a marker at the end of the recording.
std::size_t marked_count(const figure &fig, const item_style &item, std::size_t samples)
{
    const auto &ink = item.appearance;
    if (hides_endpoint(fig, item, samples) || marker_alpha(ink) == 0)
    {
        return 0;
    }
    if (marks_endpoint(item))
    {
        return 1;
    }
    const std::size_t first = ink.marker_offset().value_or(0), step = ink.marker_every().value_or(1);
    return first < samples ? 1 + (samples - 1 - first) / step : 0;
}

/// Check whether markers would look wrong without their outline. By default it has the color of the inside.
bool needs_outline(const item_appearance &ink, marker_size size)
{
    return !size.fill || ink.is_hollow() || ink.marker_edge() || (ink.points() && !ink.points()->edges.empty());
}
} // namespace

void check_capacity(const figure &fig)
{
    if (!fig.spatial())
    {
        return;
    }
    std::size_t used = 0, arrows = 0;
    const auto add = [&](std::size_t needed, const std::string &label) {
        used += needed;
        if (used > capacity)
        {
            throw std::invalid_argument(
                std::format("ImPlot cannot draw all points of \"{}\". A 3D figure has room for {} line segments, or {} "
                            "circles. Use fewer samples, marker_every() or Plotly",
                            label, capacity / vertices_per_segment, capacity / vertices(marker::circle).fill));
        }
    };

    /* Count in the order of drawing, because the last ones are lost: first all lines and arrows. */
    for (const auto &[line, item] : std::views::zip(fig.lines(), fig.styles()))
    {
        if (item.arrows)
        {
            arrows += item.arrows->count();
            if (arrows * vertices_per_arrow > capacity)
            {
                throw std::invalid_argument(std::format("ImPlot draws up to {} arrows in a 3D figure, not {}",
                                                        capacity / vertices_per_arrow, arrows));
            }
            add(item.arrows->count() * vertices_per_arrow, line->label);
        }
        /* Dashes depend on the view. A dashed line counts like a solid one, although it may need more. */
        else if (item.kind == primitive::line && item.appearance.pattern() != pattern::none)
        {
            add((line->x.size() - 1) * vertices_per_segment, line->label);
        }
    }
    for (const auto &[line, item] : std::views::zip(fig.lines(), fig.styles()))
    {
        if (item.arrows)
        {
            continue;
        }
        const auto size = vertices(item.appearance.marker().value_or(marker::circle));
        const auto count = marked_count(fig, item, line->x.size());
        if (!item.appearance.is_hollow())
        {
            add(count * size.fill, line->label);
        }
        const auto outlines = count * size.outline;
        add(needs_outline(item.appearance, size) ? outlines : std::min(outlines, capacity - used), line->label);
    }
}
} // namespace plots::detail
