/** @file
 * Describe the reference lines of flat plots and the reference planes of plots in space.
 */
#include "backend/appearance.h"
#include "lines.h"
#include "parts.h"
#include "schema.h"

#include <set>
#include <string>

namespace plots::plotly
{
namespace
{
/// Describe a line across the whole plot. Its ends are shares of the plot, so it stays complete in every zoom.
object line(const pane &place, const detail::guide &guide)
{
    const auto &[axis, value, label, ink, in_legend] = guide;
    const bool horizontal = axis == 1;
    const auto color = ink.color.value_or(gray);
    auto look = line_look(ink, color, false);
    if (detail::line_pattern(ink) == pattern::none)
    {
        look[key::width] = 0;
    }
    /* A vertical line starts at the top, because its label belongs there. */
    object result{{key::type, value::line},
                  {key::layer, value::below},
                  {key::line, std::move(look)},
                  {key::relative_x, place.id(key::x) + (horizontal ? value::whole_plot : "")},
                  {key::relative_y, place.id(key::y) + (horizontal ? "" : value::whole_plot)},
                  {key::start_x, horizontal ? 0 : value},
                  {key::end_x, horizontal ? 1 : value},
                  {key::start_y, horizontal ? value : 1},
                  {key::end_y, horizontal ? value : 0}};
    if (!label.empty())
    {
        result[key::label] = {
            {key::text, plain_text(label)},     {key::font, {{key::color, css(color, detail::line_alpha(ink))}}},
            {key::text_position, value::start}, {key::text_angle, 0},
            {key::anchor_x, value::left},       {key::anchor_y, horizontal ? value::bottom : value::top}};
    }
    if (in_legend)
    {
        result[key::show_legend] = true;
    }
    return result;
}
} // namespace

object reference_lines(std::span<const pane> panes, bool shared_legend)
{
    std::set<std::string> names;
    for (const auto &place : panes)
    {
        for (const auto &item : place.fig.lines())
        {
            names.insert(item->label);
        }
    }
    auto result = object::array();
    for (const auto &place : panes)
    {
        for (const auto &guide : place.fig.guides())
        {
            if (place.fig.spatial())
            {
                continue; /* Its planes are traces. */
            }
            result.push_back(line(place, guide));
            if (guide.in_legend)
            {
                auto &entry = result.back();
                entry[key::name] = guide.label;
                join_legend(entry, place, shared_legend, names);
                entry[key::name] = plain_text(guide.label);
                names.insert(guide.label);
            }
        }
    }
    return result;
}

void add_planes(object &result, const pane &place)
{
    const auto box = detail::data_bounds(place.fig);
    for (const auto &guide : place.fig.guides())
    {
        const auto points = place.fig.spatial() ? detail::corners(guide, box) : std::nullopt;
        if (!points)
        {
            continue;
        }
        const auto &[x, y, z] = *points;
        const auto &ink = guide.appearance;
        /* Two triangles make the rectangle: corners 0, 1, 2 and corners 0, 2, 3. */
        result.push_back({{key::type, value::mesh},
                          {key::x, x},
                          {key::y, y},
                          {key::z, z},
                          {key::i, {0, 0}},
                          {key::j, {1, 2}},
                          {key::k, {2, 3}},
                          {key::color, css(ink.color.value_or(gray))},
                          {key::opacity, ink.opacity.value_or(detail::style_defaults::plane_opacity)},
                          {key::lighting, even_light()},
                          {key::hover, value::skip}});
    }
}
} // namespace plots::plotly
