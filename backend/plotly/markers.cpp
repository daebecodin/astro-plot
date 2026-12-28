/** @file
 * Describe markers: their shape, size and colors, for a whole item or sample by sample.
 */
#include "markers.h"
#include "backend/appearance.h"
#include "schema.h"

#include <optional>

namespace plots::plotly
{
namespace
{
/// Name the marker shape on a flat plot.
const char *flat_symbol(marker shape)
{
    switch (shape)
    {
    case marker::square:
        return value::square;
    case marker::diamond:
        return value::diamond;
    case marker::up:
        return value::triangle_up;
    case marker::down:
        return value::triangle_down;
    case marker::left:
        return value::triangle_left;
    case marker::right:
        return value::triangle_right;
    case marker::cross:
        return value::thin_x;
    case marker::plus:
        return value::thin_plus;
    case marker::asterisk:
        return value::asterisk;
    case marker::vertical:
        return value::vertical;
    case marker::horizontal:
        return value::horizontal;
    case marker::star:
        return value::star;
    case marker::pentagon:
        return value::pentagon;
    case marker::hexagon:
        return value::hexagon;
    default:
        return value::circle;
    }
}

/** A marker shape that Plotly has in 3D. */
struct spatial_symbol
{
    const char *filled;
    const char *hollow; /**< Null for shapes made of strokes, which have no inside. */
    float growth;       /**< How many times wider than asked Plotly draws it, measured in version 4.4.0. */
};

/// Choose the closest of the few marker shapes that Plotly has in 3D.
constexpr spatial_symbol closest_symbol(marker shape)
{
    switch (shape)
    {
    case marker::square:
        return {value::square, value::open_square, 1.9f};
    case marker::diamond:
    case marker::up:
    case marker::down:
    case marker::left:
    case marker::right:
        return {value::diamond, value::open_diamond, 2.2f};
    case marker::cross:
    case marker::asterisk:
        return {value::x, nullptr, 3.9f};
    case marker::plus:
    case marker::vertical:
    case marker::horizontal:
        return {value::plus, nullptr, 2.1f};
    default:
        return {value::circle, value::open_circle, 1.8f};
    }
}

/**
 * Color the fill or the edge of a marker.
 *
 * A color of its own for each sample comes first, then the fixed color of the style, then color_by().
 */
void paint(object &look, const drawn_item &item, std::span<const rgb> own, std::optional<rgb> fixed,
           std::span<const entry> entries)
{
    if (own.empty() && !fixed)
    {
        own = item.points().colors;
    }
    if (!own.empty())
    {
        look[key::color] = list(entries, [&](std::size_t i) { return css(own[i]); });
        return;
    }
    if (fixed || !item.style.mapped)
    {
        look[key::color] = css(fixed.value_or(item.color));
        return;
    }
    look[key::color] = color_values(item, entries);
    look[key::color_axis] = item.place.id(value::shared_colors);
}

/// Write the width in pixels. Our marker size is a radius, and Plotly draws some shapes wider than asked.
object width(const drawn_item &item, float growth, std::span<const entry> entries)
{
    const auto &sizes = item.points().sizes;
    if (sizes.empty())
    {
        return 2 * detail::marker_radius(item.style.appearance) / growth;
    }
    return list(entries, [&](std::size_t i) { return 2 * sizes[i] / growth; });
}

/// Write the opacity. It stays out of the colors, because Plotly ignores it there in 3D.
object opacity(const drawn_item &item, std::span<const entry> entries)
{
    const auto alpha = detail::marker_alpha(item.style.appearance);
    const auto &factors = item.points().opacity;
    if (factors.empty())
    {
        return alpha;
    }
    return list(entries, [&](std::size_t i) { return alpha * factors[i]; });
}
} // namespace

object marker_look(const drawn_item &item, std::span<const entry> entries)
{
    const auto &ink = item.style.appearance;
    const auto &points = item.points();
    const auto shape = detail::marker_shape(ink);
    const auto paint_edge = [&](object &look) { paint(look, item, points.edges, ink.marker_edge(), entries); };
    const auto paint_fill = [&](object &look) { paint(look, item, points.fills, ink.marker_fill(), entries); };

    object look{{key::opacity, opacity(item, entries)}}, edge{{key::width, detail::outline_width(ink)}};
    paint_edge(edge);
    look[key::line] = std::move(edge);
    if (!item.place.fig.spatial())
    {
        look[key::symbol] = flat_symbol(shape);
        look[key::size] = width(item, 1, entries);
        if (ink.is_hollow())
        {
            look[key::color] = css(ink.marker_fill().value_or(item.color), 0);
            return look;
        }
        paint_fill(look);
        return look;
    }
    /* In 3D, a hollow marker is a shape of its own. Its color is the color of the edge. */
    const auto [filled, hollow, growth] = closest_symbol(shape);
    const bool only_edge = ink.is_hollow() || !hollow;
    look[key::symbol] = only_edge && hollow ? hollow : filled;
    look[key::size] = width(item, growth, entries);
    only_edge ? paint_edge(look) : paint_fill(look);
    return look;
}
} // namespace plots::plotly
