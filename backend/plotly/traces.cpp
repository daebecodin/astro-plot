/** @file
 * Put the lines, points and arrows of a figure together as the traces of the page.
 */
#include "backend/appearance.h"
#include "backend/palettes.h"
#include "config/theme.h"
#include "detail/range_views.h"
#include "lines.h"
#include "markers.h"
#include "parts.h"
#include "schema.h"

#include <optional>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace plots::plotly
{
namespace
{
void check_item(const detail::item_style &item, bool clipped, bool spatial)
{
    const auto &ink = item.appearance;
    reject_used({{spatial && ink.points() && !ink.points()->opacity.empty(), "points({.opacity}) in 3D"},
                 {!clipped && (spatial || item.arrows), "clip(false) in 3D and for arrows"}});
}

/// Check whether an item shows markers. A line of a single sample is drawn as a point.
bool has_markers(const detail::item_style &item, std::size_t count)
{
    const auto &ink = item.appearance;
    if (ink.marker == marker::none || std::cmp_greater_equal(detail::marker_steps(ink).start, count))
    {
        return false;
    }
    return !detail::marks_endpoint(item) || count == 1;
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
 * Mark the newest sample of an animated line.
 *
 * The page reads its position from the trace of the line. A line in several parts has no such trace, so
 * the marker then brings the whole path itself.
 */
void add_newest(object &result, const drawn_item &item, std::optional<std::size_t> line)
{
    const bool spatial = item.place.fig.spatial();
    const auto all = every_sample(item);
    const std::span newest(&all.back(), 1);
    object trace{{key::type, spatial ? value::scatter3d : value::scatter},
                 {key::name, item.data.label},
                 {key::mode, value::markers},
                 {key::marker, marker_look(item, newest)},
                 {key::legend_group, item.data.label},
                 {key::show_legend, false},
                 {key::meta, {{"show", "newest"}}}};
    add_samples(trace, item, newest);
    if (line)
    {
        trace[key::meta]["of"] = *line;
    }
    else
    {
        add_samples(trace[key::meta]["path"], item, all);
    }
    if (item.style.mapped || item.style.appearance.points())
    {
        trace[key::meta][key::marker] = marker_look(item, all);
    }
    result.push_back(std::move(trace));
}

/// Describe one line or set of points whose line has a single color.
void add_plain(object &result, const drawn_item &item, bool line, bool markers, bool animated)
{
    constexpr detail::marked_samples all{};
    const auto &ink = item.style.appearance;
    const bool spatial = item.place.fig.spatial();
    const auto marked = detail::marker_steps(ink);
    const bool only_marked = markers && marked != all;

    object trace{{key::type, spatial ? value::scatter3d : value::scatter}, {key::name, item.data.label}};
    if (line)
    {
        trace[key::line] = line_look(ink, item.color, spatial);
    }
    if (line && only_marked)
    {
        /* The line needs every sample and the markers do not. Two traces then share one legend entry. */
        trace[key::legend_group] = item.data.label;
        auto &whole = result.emplace_back(trace);
        whole[key::mode] = value::lines;
        whole[key::show_legend] = false;
        add_samples(whole, item, every_sample(item));
        if (animated)
        {
            whole[key::meta] = path(all, 1);
        }
    }
    const auto entries = only_marked ? marked_with_gaps(item) : every_sample(item);
    if (markers)
    {
        trace[key::marker] = marker_look(item, entries);
    }
    trace[key::mode] = mode(line, markers);
    add_samples(trace, item, entries);
    if (animated)
    {
        /* A marked sample fills two entries, itself and the gap after it. */
        trace[key::meta] = only_marked ? path(marked, 2) : path(all, 1);
    }
    result.push_back(std::move(trace));
}

/// Show an item with changing colors in the legend, in the middle color of its palette.
object single_color_entry(const drawn_item &item, bool line, bool markers)
{
    const auto &fig = item.place.fig;
    const detail::item_style plain{item.style.kind, plots::style(item.style.appearance)};
    const drawn_item sample{item.place, item.data, plain, item.style.mapped ? middle_color(fig) : item.color};
    object look{{key::mode, mode(line, markers)}};
    if (line)
    {
        look[key::line] = line_look(plain.appearance, sample.color, fig.spatial());
    }
    if (markers)
    {
        look[key::marker] = marker_look(sample, {});
    }
    return legend_entry(item.data.label, look, fig.spatial());
}

/// Describe one line or set of points.
void add_item(object &result, const drawn_item &item, bool animated)
{
    const auto &data = item.data;
    const bool line = detail::has_stroke(item.style), markers = has_markers(item.style, data.x.size());
    const bool newest = animated && detail::marks_endpoint(item.style);
    if (!changes_color(item) || !(line || markers))
    {
        add_plain(result, item, line, markers, animated);
        if (newest)
        {
            const auto whole = result.size() - 1;
            result[whole][key::legend_group] = data.label;
            add_newest(result, item, whole);
        }
        return;
    }
    result.push_back(single_color_entry(item, line, markers));
    const auto whole = line ? add_colored_line(result, item, animated) : std::nullopt;
    if (markers)
    {
        add_plain(result, item, false, true, animated);
        result.back()[key::legend_group] = data.label;
        result.back()[key::show_legend] = false;
    }
    if (newest)
    {
        add_newest(result, item, whole);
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
            const auto color = item.appearance.color.value_or(colors.series_color(i));
            add_item(result, {place, *line, item, color}, !fig.times().empty());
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

void join_legend(object &entry, const pane &place, bool shared, const std::set<std::string> &earlier)
{
    if (!shared || place.inset)
    {
        separate_legend(entry, place);
        return;
    }
    /* A click on a group then works in every pane. */
    const std::string name = entry[key::name];
    entry[key::legend_group] = name;
    if (earlier.contains(name))
    {
        entry[key::show_legend] = false;
    }
}

rgb middle_color(const figure &fig)
{
    const auto palette = detail::palette_stops(fig.colormap());
    return detail::from_hex(palette[palette.size() / 2]);
}

object legend_entry(const std::string &name, const object &look, bool spatial)
{
    const auto nothing = object::array({nullptr});
    object entry{{key::type, spatial ? value::scatter3d : value::scatter},
                 {key::name, name},
                 {key::legend_group, name},
                 {key::x, nothing},
                 {key::y, nothing}};
    entry.update(look);
    if (spatial)
    {
        entry[key::z] = nothing;
    }
    return entry;
}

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
            join_legend(result[i], place, shared_legend, names);
            result[i][key::name] = plain_text(result[i][key::name].get<std::string>());
        }
        const auto planes = result.size();
        add_planes(result, place);
        for (auto i = planes; i < result.size(); ++i)
        {
            attach(result[i], place);
        }
        for (const auto &line : place.fig.lines())
        {
            names.insert(line->label); /* Insets come last, so their names do not matter. */
        }
    }
    return result;
}
} // namespace plots::plotly
