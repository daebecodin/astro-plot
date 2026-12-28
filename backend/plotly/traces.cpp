/** @file
 * Describe the lines and points of a figure, with their dashes and markers.
 */
#include "backend/appearance.h"
#include "backend/stroke.h"
#include "config/theme.h"
#include "detail/range_views.h"
#include "parts.h"
#include "schema.h"

#include <limits>
#include <set>
#include <utility>
#include <vector>

namespace plots::plotly
{
namespace
{
void check_item(const detail::item_style &item, bool clipped, bool spatial)
{
    const auto &ink = item.appearance;
    reject_used({{item.mapped && !item.arrows, "color_by() on lines and points"},
                 {ink.points() != nullptr, "points() and size_by()"},
                 {ink.tooltip() != nullptr, "tooltip()"},
                 {!clipped && (spatial || item.arrows), "clip(false) in 3D and for arrows"}});
}

/// Choose the closest of the few dash patterns that Plotly has in 3D.
const char *closest_dash(pattern preset)
{
    switch (preset)
    {
    case pattern::solid:
        return value::solid;
    case pattern::dotted:
    case pattern::dense_dot:
    case pattern::loose_dot:
        return value::dotted;
    case pattern::dashdot:
    case pattern::dashdotdot:
        return value::dashdot;
    case pattern::long_dash:
        return value::long_dash;
    default:
        return value::dashed;
    }
}

/// Write the dash and gap lengths of a preset, such as "8px,4px". In 3D, Plotly accepts only names.
std::string dash(pattern preset, bool spatial)
{
    if (spatial || preset == pattern::solid)
    {
        return closest_dash(preset);
    }
    std::string result;
    for (const int length : detail::lengths(preset))
    {
        result += std::format("{}{}px", result.empty() ? "" : ",", length);
    }
    return result;
}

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

object line_look(const plots::style &ink, rgb color, bool spatial)
{
    return {{key::color, css(color, detail::line_alpha(ink))},
            {key::width, detail::line_width(ink)},
            {key::dash, dash(ink.pattern().value_or(pattern::solid), spatial)}};
}

/** The colors of a marker and its width in pixels. Our marker size is a radius. */
struct marker_paint
{
    rgb fill, edge;
    float diameter;
};

marker_paint paint(const plots::style &ink, rgb color)
{
    return {ink.marker_fill().value_or(color), ink.marker_edge().value_or(color), 2 * detail::marker_radius(ink)};
}

object flat_marker(const plots::style &ink, rgb color)
{
    const auto [fill, edge, diameter] = paint(ink, color);
    return {{key::symbol, flat_symbol(ink.marker().value_or(marker::circle))},
            {key::size, diameter},
            {key::color, css(fill, ink.is_hollow() ? 0 : 1)}};
}

/// In 3D, a hollow marker is a shape of its own. Its color is the color of the edge.
object spatial_marker(const plots::style &ink, rgb color)
{
    const auto [fill, edge, diameter] = paint(ink, color);
    const auto [filled, hollow, growth] = closest_symbol(ink.marker().value_or(marker::circle));
    const bool only_edge = ink.is_hollow() || !hollow;
    return {{key::symbol, only_edge && hollow ? hollow : filled},
            {key::size, diameter / growth},
            {key::color, css(only_edge ? edge : fill)}};
}

/// Describe a marker. The opacity stays out of the colors, because Plotly ignores it there in 3D.
object marker_look(const plots::style &ink, rgb color, bool spatial)
{
    object look = spatial ? spatial_marker(ink, color) : flat_marker(ink, color);
    look[key::opacity] = detail::marker_alpha(ink);
    look[key::line] = {{key::color, css(paint(ink, color).edge)},
                       {key::width, ink.marker_width().value_or(detail::line_width(ink))}};
    return look;
}

/// Check whether an item shows markers. A line of a single sample is drawn as a point.
bool has_markers(const detail::item_style &item, std::size_t count)
{
    const auto &ink = item.appearance;
    if (ink.marker() == marker::none || std::cmp_greater_equal(ink.marker_offset().value_or(0), count))
    {
        return false;
    }
    return !detail::marks_endpoint(item) || count == 1;
}

bool marks_every_sample(const plots::style &ink)
{
    return ink.marker_every().value_or(1) == 1 && ink.marker_offset().value_or(0) == 0;
}

const char *mode(bool line, bool markers)
{
    if (line)
    {
        return markers ? value::lines_and_markers : value::lines;
    }
    return markers ? value::markers : value::nothing;
}

/**
 * Pick the samples that carry a marker, each followed by a gap.
 *
 * The gap is a NaN, which becomes null in the page. It stops Plotly from connecting the picked samples,
 * so that a trace can show its line in the legend without drawing it.
 */
std::vector<double> marked_samples(samples values, const plots::style &ink)
{
    std::vector<double> result;
    const auto first = ink.marker_offset().value_or(0), step = ink.marker_every().value_or(1);
    for (const auto i : detail::strided_indices(first, values.size(), step))
    {
        result.push_back(values[i]);
        result.push_back(std::numeric_limits<double>::quiet_NaN());
    }
    return result;
}

/// Store every coordinate, or only those of the marked samples. A missing sample (NaN) becomes a gap.
void add_coordinates(object &trace, const detail::curve &data, const plots::style &ink, bool only_marked)
{
    const auto store = [&](const char *name, samples values) {
        trace[name] = only_marked ? object(marked_samples(values, ink)) : object(values);
    };
    const auto [x, y, z] = data.coordinates();
    store(key::x, x);
    store(key::y, y);
    if (!z.empty())
    {
        store(key::z, z);
    }
}

/**
 * Tell the page which entries of a trace are visible after a number of samples.
 *
 * Sample `first` and every `every`-th one after it fill `size` entries each.
 */
object path(std::size_t first, std::size_t every, std::size_t size)
{
    return {{"show", "path"}, {"first", first}, {"every", every}, {"size", size}};
}

/// Mark the newest sample of an animated line, which is the last trace so far.
void add_newest(object &result, const detail::curve &data, const detail::item_style &item, rgb color, bool spatial)
{
    const auto line = result.size() - 1;
    object trace{{key::type, spatial ? value::scatter3d : value::scatter},
                 {key::name, data.label},
                 {key::mode, value::markers},
                 {key::marker, marker_look(item.appearance, color, spatial)},
                 {key::legend_group, data.label},
                 {key::show_legend, false},
                 {key::meta, {{"show", "newest"}, {"of", line}}}};
    for (const char *axis : {key::x, key::y, key::z})
    {
        if (result[line].contains(axis))
        {
            trace[axis] = object::array({result[line][axis].back()});
        }
    }
    result[line][key::legend_group] = data.label;
    result.push_back(std::move(trace));
}

/// Describe one line or set of points.
void add_item(object &result, const detail::curve &data, const detail::item_style &item, rgb cycle_color,
              bool spatial, bool animated)
{
    const auto &ink = item.appearance;
    const auto color = ink.color().value_or(cycle_color);
    const bool line = item.kind == detail::primitive::line && ink.pattern() != pattern::none;
    const bool markers = has_markers(item, data.x.size());
    const bool only_marked = markers && !marks_every_sample(ink);

    object trace{{key::type, spatial ? value::scatter3d : value::scatter}, {key::name, data.label}};
    if (line)
    {
        trace[key::line] = line_look(ink, color, spatial);
    }
    if (line && only_marked)
    {
        /* The line needs every sample and the markers do not. Two traces then share one legend entry. */
        trace[key::legend_group] = data.label;
        auto &whole = result.emplace_back(trace);
        whole[key::mode] = value::lines;
        whole[key::show_legend] = false;
        add_coordinates(whole, data, ink, false);
        if (animated)
        {
            whole[key::meta] = path(0, 1, 1);
        }
    }
    if (markers)
    {
        trace[key::marker] = marker_look(ink, color, spatial);
    }
    trace[key::mode] = mode(line, markers);
    add_coordinates(trace, data, ink, only_marked);
    if (animated)
    {
        /* A marked sample fills two entries, itself and the gap after it. */
        trace[key::meta] = only_marked ? path(ink.marker_offset().value_or(0), ink.marker_every().value_or(1), 2)
                                       : path(0, 1, 1);
    }
    result.push_back(std::move(trace));
    if (animated && detail::marks_endpoint(item))
    {
        add_newest(result, data, item, color, spatial);
    }
}
/// Add every line, set of points and vector field of one figure.
void add_figure(object &result, const pane &place, const theme &colors)
{
    const auto &fig = place.fig;
    for (const auto &[i, line] : detail::enumerate(fig.lines()))
    {
        const auto &item = fig.styles()[i];
        check_item(item, fig.clipped(), fig.spatial());
        if (item.arrows)
        {
            add_arrows(result, place, i, colors);
        }
        else
        {
            add_item(result, *line, item, colors.series_color(i), fig.spatial(), !fig.times().empty());
        }
    }
}

/// Connect a trace with the axes and the clock of its pane.
void attach(object &trace, const pane &place)
{
    if (!place.fig.clipped())
    {
        trace[key::clip] = false;
    }
    if (place.clock && trace.contains(key::meta))
    {
        trace[key::meta]["clock"] = *place.clock;
    }
    if (place.number == 1)
    {
        return;
    }
    if (place.fig.spatial())
    {
        trace[key::scene] = place.id(key::scene);
        return;
    }
    trace[key::x_axis] = place.id(key::x);
    trace[key::y_axis] = place.id(key::y);
}

/// Let all panes use one legend, where each name appears once. A click then works in every pane.
void share_legend(object &trace, const std::set<std::string> &earlier)
{
    const std::string name = trace[key::name];
    trace[key::legend_group] = name;
    if (earlier.contains(name))
    {
        trace[key::show_legend] = false;
    }
}

/// Give a pane its own legend. The names of groups count for the whole page, so they need a number as well.
void separate_legend(object &trace, const pane &place)
{
    if (place.number == 1)
    {
        return;
    }
    trace[key::legend] = place.id(key::legend);
    if (trace.contains(key::legend_group))
    {
        trace[key::legend_group] = std::format("{}: {}", place.number, trace[key::legend_group].get<std::string>());
    }
}
} // namespace

object traces(std::span<const pane> panes, bool shared_legend, const theme &colors)
{
    auto result = object::array();
    std::set<std::string> names;
    for (const auto &place : panes)
    {
        const auto first = result.size();
        add_figure(result, place, colors);
        for (auto i = first; i < result.size(); ++i)
        {
            attach(result[i], place);
            if (shared_legend && !place.inset)
            {
                share_legend(result[i], names);
            }
            else
            {
                separate_legend(result[i], place);
            }
        }
        for (const auto &line : place.fig.lines())
        {
            names.insert(line->label); /* Insets come last, so their names do not matter. */
        }
    }
    return result;
}
} // namespace plots::plotly
