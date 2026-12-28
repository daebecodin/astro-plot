/** @file
 * Describe the title, axes, colors and legend of a figure.
 */
#include "backend/bounds.h"
#include "backend/palettes.h"
#include "config/theme.h"
#include "parts.h"
#include "schema.h"

#include <algorithm>
#include <optional>

namespace plots::plotly
{
namespace
{
void check_axis(const axis &settings, const detail::axis_options &options)
{
    reject_used({{settings.scaling == scale::symlog, "symlog axes"},
                 {options.zoom.has_value(), "zoom limits"},
                 {options.ticks && options.ticks->keep, "custom ticks next to the automatic ones"}});
}

bool has_arrows(const figure &fig)
{
    return std::ranges::any_of(fig.styles(), [](const auto &item) { return item.arrows != nullptr; });
}

/**
 * Find the visible range of an axis, or return nothing to let Plotly fit the data.
 *
 * An animation needs room for the whole recording from the start, so that the view stands still. Plotly
 * would also cut off arrows, because it fits only the points where they begin.
 */
std::optional<limits> visible_range(const figure &fig, const axis &settings, std::size_t dimension)
{
    const bool log = settings.scaling == scale::logarithmic;
    if (settings.range)
    {
        return place(*settings.range, log);
    }
    if (fig.times().empty() && !has_arrows(fig))
    {
        return std::nullopt;
    }
    limits bounds = detail::empty_range;
    detail::extend_bounds(bounds, fig, dimension);
    if (bounds.lower > bounds.upper)
    {
        return std::nullopt;
    }
    constexpr double margin = .05; /* Share of the range that stays free on each side. */
    const auto [lower, upper] =
        place(bounds.lower == bounds.upper ? detail::expand_constant(bounds.lower, log) : bounds, log);
    const double space = margin * (upper - lower);
    return limits{lower - space, upper + space};
}

/// Set the visible range and how far the reader can move it.
void add_limits(object &result, std::optional<limits> range, const axis &settings, const detail::axis_options &options)
{
    if (range)
    {
        const auto [lower, upper] = *range;
        result[key::range] = options.invert ? object{upper, lower} : object{lower, upper};
    }
    else if (options.invert)
    {
        result[key::fit] = value::reversed;
    }
    if (options.bounds)
    {
        const auto [lower, upper] = place(*options.bounds, settings.scaling == scale::logarithmic);
        result[key::smallest] = lower;
        result[key::largest] = upper;
    }
}

/// Write a printf format for Plotly. "~" drops trailing zeros, as the general format of printf does.
std::string number_format(const detail::tick_format &numbers)
{
    return std::format(".{}{}{}", numbers.precision, numbers.mode == format::general ? "~" : "", numbers.specifier());
}

/// Set tick positions, labels and number format. Positions are plain values, also on a log axis.
void add_ticks(object &result, const axis &settings, const detail::axis_options &options)
{
    /* Plotly labels every 2, 3, 4 ... on a log axis. That is too dense for formatted numbers. */
    constexpr int most_log_ticks = 5;
    if (options.ticks)
    {
        result[key::tick_mode] = value::listed;
        result[key::tick_values] = options.ticks->values;
        if (!options.ticks->labels.empty())
        {
            result[key::tick_labels] = options.ticks->labels;
        }
    }
    if (!options.numbers)
    {
        result[key::exponents] = value::scientific;
        return;
    }
    result[key::tick_format] = number_format(*options.numbers);
    if (settings.scaling == scale::logarithmic && !options.ticks)
    {
        result[key::most_ticks] = most_log_ticks;
    }
}

object axis_layout(const figure &fig, const axis &settings, std::size_t dimension, const theme &colors)
{
    const auto &options = fig.options(dimension);
    const bool grid = fig.grid_visible();
    check_axis(settings, options);
    object result{{key::title, {{key::text, settings.label}}},
                  {key::color, css(colors.axis)},
                  {key::type, settings.scaling == scale::logarithmic ? value::logarithmic : value::linear},
                  {key::show_grid, grid},
                  {key::show_zero, grid},
                  {key::show_tick_labels, fig.ticks_visible()}};
    if (grid)
    {
        result[key::grid_color] = css(colors.grid);
        result[key::zero_color] = css(colors.axis);
    }
    add_limits(result, visible_range(fig, settings, dimension), settings, options);
    add_ticks(result, settings, options);
    return result;
}

/// Place the axes on a flat plot, or inside the box of a 3D scene.
void add_axes(object &layout, const figure &fig, const theme &colors)
{
    auto &place = fig.spatial() ? layout[key::scene] : layout;
    place[key::x_axis] = axis_layout(fig, fig.xaxis(), 0, colors);
    place[key::y_axis] = axis_layout(fig, fig.yaxis(), 1, colors);
    if (fig.spatial())
    {
        place[key::z_axis] = axis_layout(fig, fig.zaxis(), 2, colors);
        place[key::box_shape] = fig.equal_scale() ? value::box_like_data : value::box_like_cube;
        place[key::background] = css(colors.plot);
        layout[key::legend][key::marker_sizes] = value::constant; /* The sizes are corrected only for the 3D view. */
        return;
    }
    place[key::plot_color] = css(colors.plot);
    place[key::x_axis][key::widen_margin] = true; /* Make room for long tick labels. */
    place[key::y_axis][key::widen_margin] = true;
    if (fig.equal_scale())
    {
        place[key::y_axis][key::same_scale_as] = key::x;
    }
}

/// List positions between 0 and 1 with their colors. Separate colors get a step instead of a blend.
object color_stops(palette map)
{
    const auto colors = detail::palette_stops(map);
    const auto count = static_cast<double>(colors.size());
    auto result = object::array();
    for (const auto &[i, color] : detail::enumerate(colors))
    {
        const auto name = css(detail::from_hex(color));
        if (detail::is_categorical(map))
        {
            result.push_back({i / count, name});
            result.push_back({(i + 1) / count, name});
        }
        else
        {
            result.push_back({i / (count - 1), name});
        }
    }
    return result;
}

/// Label a color bar. Plotly has no log color scale, so its labels are written here.
void add_color_ticks(object &bar, limits range, const detail::tick_format &numbers, bool logarithmic)
{
    if (!logarithmic)
    {
        bar[key::tick_format] = number_format(numbers);
        return;
    }
    constexpr int intervals = 5;
    const auto format = std::format("{{:.{}{}}}", numbers.precision, numbers.specifier());
    const auto [lower, upper] = place(range, true);
    bar[key::tick_mode] = value::listed;
    for (int i = 0; i <= intervals; ++i)
    {
        const double position = std::lerp(lower, upper, double(i) / intervals), value = std::pow(10, position);
        bar[key::tick_values].push_back(position);
        bar[key::tick_labels].push_back(std::vformat(format, std::make_format_args(value)));
    }
}

/// Describe the color scale that all fields share, with its bar at the side.
void add_colors(object &layout, const figure &fig, const theme &colors)
{
    const auto settings = fig.color_axis();
    if (!settings.range)
    {
        return;
    }
    const auto [lower, upper] = place(*settings.range, fig.log_colors());
    object bar{{key::title, {{key::text, settings.label}}}};
    add_color_ticks(bar, *settings.range, fig.color_format(), fig.log_colors());
    layout[key::color_axis] = {{key::color_scale, color_stops(fig.colormap())},
                               {key::reversed_scale, fig.reversed()},
                               {key::color_min, lower},
                               {key::color_max, upper},
                               {key::show_scale, fig.has_colorbar()},
                               {key::color_bar, std::move(bar)}};
    if (fig.has_colorbar())
    {
        /* The bar takes the place of the legend, so the legend moves into the corner of the plot. */
        layout[key::legend].update(
            {{key::x, .99}, {key::anchor_x, value::right}, {key::background, css(colors.legend)}});
    }
}

/**
 * Choose what dragging does. In 3D the wheel also works only while dragging does something.
 *
 * A flat plot moves, as it does in ImPlot. Plotly would draw a box to zoom into.
 */
object drag_mode(const window &settings, bool spatial)
{
    if (spatial && settings.rotate)
    {
        return value::turn;
    }
    if (settings.pan)
    {
        return value::pan;
    }
    return spatial && settings.zoom ? object(value::zoom) : object(false);
}

/// Set how the plot reacts to the mouse.
void add_input(object &layout, const figure &fig, const window &settings)
{
    auto &place = fig.spatial() ? layout[key::scene] : layout;
    place[key::drag_mode] = drag_mode(settings, fig.spatial());
    place[key::hover_mode] = settings.hover ? object(value::closest) : object(false);
    layout[key::hover_label] = {{key::background, css(settings.theme.tooltip)}};
}

/// Check whether nothing is drawn around the data. Plotly would still leave room for a title and labels.
bool only_data(const figure &fig)
{
    const bool labels = !fig.xaxis().label.empty() || !fig.yaxis().label.empty() ||
                        (fig.spatial() && !fig.zaxis().label.empty());
    return fig.title().empty() && !labels && !fig.ticks_visible() && !fig.legend_visible() && !fig.has_colorbar();
}
} // namespace

object layout(const figure &fig, const window &settings)
{
    const auto &colors = settings.theme;
    object result{{key::title, {{key::text, fig.title()}, {key::font, {{key::color, css(colors.title)}}}}},
                  {key::font, {{key::color, css(colors.text)}}},
                  {key::page_color, css(colors.frame)},
                  {key::show_legend, fig.legend_visible()}};
    if (!settings.font.empty())
    {
        result[key::font][key::font_family] = value::page_font;
    }
    if (only_data(fig))
    {
        const float space = colors.padding;
        result[key::margin] = {{"l", space}, {"r", space}, {"t", space}, {"b", space}};
    }
    add_axes(result, fig, colors);
    add_colors(result, fig, colors);
    add_input(result, fig, settings);
    return result;
}
} // namespace plots::plotly
