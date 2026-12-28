/** @file
 * Describe lines: their width, dashes and color, also when the color changes from sample to sample.
 *
 * In 3D, Plotly takes a color for each sample. A flat line has only one color, so it is divided into parts.
 */
#include "lines.h"
#include "backend/appearance.h"
#include "backend/palettes.h"
#include "backend/stroke.h"
#include "schema.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace plots::plotly
{
namespace
{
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

/** Colors of a flat line. Each one is a trace, and more of them make the page slow. */
constexpr std::size_t color_steps = 32;

rgb blend(rgb from, rgb to, float share)
{
    const auto channel = [share](int a, int b) { return static_cast<int>(std::lround(std::lerp(a, b, share))); };
    return {channel(from.red, to.red), channel(from.green, to.green), channel(from.blue, to.blue)};
}

/// Find the color of a position between 0 and 1, rounded to one of the color steps.
rgb palette_color(palette map, float position)
{
    const auto stops = detail::palette_stops(map);
    const auto step_of = [position](std::size_t steps) {
        return std::min(static_cast<std::size_t>(position * steps), steps - 1);
    };
    if (detail::is_categorical(map))
    {
        return detail::from_hex(stops[step_of(stops.size())]);
    }
    const float middle = (step_of(color_steps) + .5f) / color_steps, along = middle * (stops.size() - 1);
    const auto before = static_cast<std::size_t>(along);
    return blend(detail::from_hex(stops[before]), detail::from_hex(stops[before + 1]), along - before);
}

/// Choose the color of one sample. Its own color wins over color_by().
rgb sample_color(const drawn_item &item, const axis &scale, std::size_t i)
{
    const auto &fig = item.place.fig;
    if (const auto &own = item.points().colors; !own.empty())
    {
        return own[i];
    }
    if (!item.style.mapped)
    {
        return item.color;
    }
    const auto position = detail::normalize(item.style.mapped->field.values()[i], *scale.range, scale.scaling);
    return palette_color(fig.colormap(), fig.reversed() ? 1 - position : position);
}

/// Collect the pieces of the line that have the same color. The piece after a sample has the color of that sample.
std::map<std::string, std::vector<entry>> parts_by_color(const drawn_item &item)
{
    const auto scale = item.place.fig.color_axis();
    const auto alpha = detail::line_alpha(item.style.appearance);
    const auto &opacity = item.points().opacity;
    std::map<std::string, std::vector<entry>> parts;
    for (std::size_t i = 1; i < item.data.x.size(); ++i)
    {
        const auto before = i - 1;
        const auto color = css(sample_color(item, scale, before), opacity.empty() ? alpha : alpha * opacity[before]);
        auto &part = parts[color];
        if (part.empty() || part.back().sample != before)
        {
            if (!part.empty())
            {
                part.push_back({part.back().sample, true});
            }
            part.push_back({before});
        }
        part.push_back({i});
    }
    reject_used({{parts.size() > color_steps, "points() with more than 32 colors or opacities on a line in 2D"}});
    return parts;
}

/**
 * Add an invisible point that uses the color scale of the pane.
 *
 * Plotly shows a color bar only if a trace refers to its scale, and the parts of a line have fixed colors.
 */
void keep_color_bar(object &result, const drawn_item &item)
{
    const auto nothing = object::array({nullptr});
    result.push_back({{key::type, value::scatter},
                      {key::name, item.data.label},
                      {key::mode, value::markers},
                      {key::x, nothing},
                      {key::y, nothing},
                      {key::marker,
                       {{key::color, object::array({0})}, {key::color_axis, item.place.id(value::shared_colors)}}},
                      {key::legend_group, item.data.label},
                      {key::show_legend, false}});
}

/// Color a line in space sample by sample.
object spatial_line(const drawn_item &item, bool animated)
{
    const auto &ink = item.style.appearance;
    const auto all = every_sample(item);
    object line = line_look(ink, item.color, true);
    if (const auto &own = item.points().colors; !own.empty())
    {
        line[key::color] = list(all, [&](std::size_t i) { return css(own[i]); });
    }
    else
    {
        line[key::color] = color_values(item, all);
        line[key::color_axis] = item.place.id(value::shared_colors);
    }
    object trace{{key::type, value::scatter3d}, {key::line, std::move(line)}, {key::opacity, detail::line_alpha(ink)}};
    add_samples(trace, item, all);
    if (animated)
    {
        trace[key::meta] = path({}, 1);
    }
    return trace;
}

/// Draw the pieces of one color as a single trace.
object flat_part(const drawn_item &item, const std::string &color, std::span<const entry> entries, bool animated)
{
    object line = line_look(item.style.appearance, item.color, false);
    line[key::color] = color;
    object trace{{key::type, value::scatter}, {key::line, std::move(line)}};
    add_samples(trace, item, entries);
    if (animated)
    {
        /* The page needs to know which sample each entry belongs to. */
        trace[key::meta] = {{"show", "part"}, {"samples", list(entries, std::identity{})}};
    }
    return trace;
}
} // namespace

float drawn_width(const plots::style &ink, bool spatial)
{
    constexpr float growth = 2; /* Plotly 4.4.0 draws lines in 3D half as wide as asked, as measured in Chrome. */
    return detail::line_width(ink) * (spatial ? growth : 1);
}

object line_look(const plots::style &ink, rgb color, bool spatial)
{
    return {{key::color, css(color, detail::line_alpha(ink))},
            {key::width, drawn_width(ink, spatial)},
            {key::dash, dash(detail::line_pattern(ink), spatial)}};
}

bool changes_color(const drawn_item &item)
{
    const auto &points = item.points();
    return item.style.mapped || !points.colors.empty() || !points.opacity.empty();
}

std::optional<std::size_t> add_colored_line(object &result, const drawn_item &item, bool animated)
{
    const auto add = [&](object trace) {
        trace[key::name] = item.data.label;
        trace[key::mode] = value::lines;
        trace[key::legend_group] = item.data.label;
        trace[key::show_legend] = false;
        result.push_back(std::move(trace));
    };
    if (item.place.fig.spatial())
    {
        add(spatial_line(item, animated));
        return result.size() - 1;
    }
    for (const auto &[color, entries] : parts_by_color(item))
    {
        add(flat_part(item, color, entries, animated));
    }
    if (item.style.mapped)
    {
        keep_color_bar(result, item);
    }
    return std::nullopt;
}
} // namespace plots::plotly
