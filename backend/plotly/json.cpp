/** @file
 * Turn a figure into the data and layout that Plotly draws.
 */
#include "config/theme.h"
#include "detail/range_views.h"
#include "plots/plotly.h"
#include "schema.h"

#include <format>
#include <initializer_list>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace plots::plotly
{
namespace
{
using object = nlohmann::json;

struct setting
{
    bool used;
    const char *name;
};

/// Name the first setting the page would lose, instead of drawing a figure without it.
void reject_used(std::initializer_list<setting> settings)
{
    for (const auto &[used, name] : settings)
    {
        if (used)
        {
            throw std::invalid_argument(std::format("Not supported by plotly yet: {}", name));
        }
    }
}

void check_figure(const figure &fig)
{
    detail::throw_if(fig.lines().empty(), "Add a series to each figure");
    constexpr std::array<double, 3> cube{1, 1, 1};
    reject_used({{!fig.times().empty(), "playback"},
                 {!fig.annotations().empty(), "annotations"},
                 {!fig.guides().empty(), "reference lines and planes"},
                 {fig.has_colorbar(), "color bars"},
                 {fig.focus().has_value(), "focus()"},
                 {fig.box_scale() != cube, "box_scale()"},
                 {fig.initial_view() != view{}, "a start view"},
                 {!fig.grid_visible().value_or(true), "hidden grid lines"},
                 {fig.legend_options() != legend{}, "legend settings"}});
}

void check_axis(const axis &settings, const detail::axis_options &options)
{
    reject_used({{settings.scaling == scale::symlog, "symlog axes"},
                 {settings.range.has_value(), "axis limits"},
                 {options.bounds || options.zoom, "zoom limits"},
                 {options.invert, "inverted axes"},
                 {!options.fit.value_or(true), "axes without fitting"},
                 {options.ticks != nullptr, "custom ticks"},
                 {options.numbers.has_value(), "tick formats"}});
}

/** Marker settings that change a line only show up once it has markers. */
bool line_has_markers(const plots::style &ink)
{
    const bool sampled = ink.marker_every() || ink.marker_offset();
    return ink.marker().value_or(sampled ? marker::circle : marker::none) != marker::none;
}

bool has_marker_details(const plots::style &ink)
{
    return ink.marker_fill() || ink.marker_edge() || ink.marker_width() || ink.marker_opacity() ||
           ink.marker_every() || ink.marker_offset() || ink.is_hollow();
}

void check_item(const detail::item_style &item)
{
    const auto &ink = item.appearance;
    reject_used({{item.mapped != nullptr, "color_by()"},
                 {ink.points() != nullptr, "points() and size_by()"},
                 {ink.tooltip() != nullptr, "tooltip()"},
                 {ink.opacity().value_or(1) != 1, "opacity"}});
    if (item.kind == detail::primitive::line)
    {
        reject_used({{ink.pattern().value_or(pattern::solid) != pattern::solid, "dashed and hidden lines"},
                     {line_has_markers(ink), "markers on lines"}});
        return;
    }
    reject_used({{ink.marker().value_or(marker::circle) != marker::circle, "marker shapes other than circles"},
                 {has_marker_details(ink), "marker fill, edge, opacity and sampling"}});
}

std::string css(rgb color)
{
    return std::format("#{:02x}{:02x}{:02x}", color.red, color.green, color.blue);
}

object line_look(const plots::style &ink, rgb color)
{
    const float width = ink.width().value_or(detail::style_defaults::width);
    return {{key::mode, value::lines}, {key::line, {{key::color, css(color)}, {key::width, width}}}};
}

object point_look(const plots::style &ink, rgb color)
{
    /* Our marker size is a radius. Plotly's is a diameter. */
    const float diameter = 2 * ink.marker_size().value_or(detail::style_defaults::marker_size);
    return {{key::mode, value::markers}, {key::marker, {{key::color, css(color)}, {key::size, diameter}}}};
}

/// Describe one line or set of points. A missing sample (NaN) becomes null, which Plotly draws as a gap.
object trace(const detail::curve &data, const detail::item_style &item, rgb cycle_color, bool spatial)
{
    const auto &ink = item.appearance;
    const auto color = ink.color().value_or(cycle_color);
    const auto [x, y, z] = data.coordinates();

    auto result = item.kind == detail::primitive::line ? line_look(ink, color) : point_look(ink, color);
    result[key::type] = spatial ? value::scatter3d : value::scatter;
    result[key::name] = data.label;
    result[key::x] = x;
    result[key::y] = y;
    if (spatial)
    {
        result[key::z] = z;
    }
    return result;
}

object traces(const figure &fig)
{
    auto result = object::array();
    for (const auto &[i, line] : detail::enumerate(fig.lines()))
    {
        const auto &item = fig.styles()[i];
        check_item(item);
        result.push_back(trace(*line, item, theme::dark.series_color(i), fig.spatial()));
    }
    return result;
}

object axis_layout(const axis &settings, const detail::axis_options &options)
{
    check_axis(settings, options);
    return {{key::title, {{key::text, settings.label}}},
            {key::type, settings.scaling == scale::logarithmic ? value::logarithmic : value::linear},
            {key::grid_color, css(theme::dark.grid)},
            {key::zero_color, css(theme::dark.axis)}};
}

/// Place the axes on a flat plot, or inside the box of a 3D scene.
void add_axes(object &layout, const figure &fig)
{
    auto &place = fig.spatial() ? layout[key::scene] : layout;
    place[key::x_axis] = axis_layout(fig.xaxis(), fig.options(0));
    place[key::y_axis] = axis_layout(fig.yaxis(), fig.options(1));
    if (fig.spatial())
    {
        place[key::z_axis] = axis_layout(fig.zaxis(), fig.options(2));
        place[key::box_shape] = fig.equal_scale() ? value::box_like_data : value::box_like_cube;
        place[key::scene_color] = css(theme::dark.plot);
        return;
    }
    place[key::plot_color] = css(theme::dark.plot);
    if (fig.equal_scale())
    {
        place[key::y_axis][key::same_scale_as] = key::x;
    }
}

object layout(const figure &fig)
{
    object result{{key::title, {{key::text, fig.title()}}},
                  {key::font, {{key::color, css(theme::dark.text)}}},
                  {key::page_color, css(theme::dark.frame)},
                  {key::show_legend, fig.legend_visible().value_or(true)}};
    add_axes(result, fig);
    return result;
}
} // namespace

std::string json(const figure &fig)
{
    check_figure(fig);
    return object{{key::data, traces(fig)}, {key::layout, layout(fig)}}.dump();
}
} // namespace plots::plotly
