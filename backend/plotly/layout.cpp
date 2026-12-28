/** @file
 * Describe the title, axes, colors and legend of a figure.
 */
#include "config/theme.h"
#include "parts.h"
#include "schema.h"

#include <cmath>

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

/// Set the visible range and how far the reader can move it.
void add_limits(object &result, const axis &settings, const detail::axis_options &options)
{
    /* On a log axis, Plotly wants powers of ten: 2 instead of 100. */
    const auto place = [&](double value) {
        return settings.scaling == scale::logarithmic ? std::log10(value) : value;
    };
    if (settings.range)
    {
        const auto [lower, upper] = *settings.range;
        const auto [first, last] = options.invert ? limits{upper, lower} : limits{lower, upper};
        result[key::range] = {place(first), place(last)};
    }
    else if (options.invert)
    {
        result[key::fit] = value::reversed;
    }
    if (options.bounds)
    {
        const auto [lower, upper] = *options.bounds;
        result[key::smallest] = place(lower);
        result[key::largest] = place(upper);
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

object axis_layout(const axis &settings, const detail::axis_options &options, bool grid)
{
    check_axis(settings, options);
    object result{{key::title, {{key::text, settings.label}}},
                  {key::type, settings.scaling == scale::logarithmic ? value::logarithmic : value::linear},
                  {key::show_grid, grid},
                  {key::show_zero, grid}};
    if (grid)
    {
        result[key::grid_color] = css(theme::dark.grid);
        result[key::zero_color] = css(theme::dark.axis);
    }
    add_limits(result, settings, options);
    add_ticks(result, settings, options);
    return result;
}

/// Place the axes on a flat plot, or inside the box of a 3D scene.
void add_axes(object &layout, const figure &fig)
{
    const bool grid = fig.grid_visible().value_or(true);
    auto &place = fig.spatial() ? layout[key::scene] : layout;
    place[key::x_axis] = axis_layout(fig.xaxis(), fig.options(0), grid);
    place[key::y_axis] = axis_layout(fig.yaxis(), fig.options(1), grid);
    if (fig.spatial())
    {
        place[key::z_axis] = axis_layout(fig.zaxis(), fig.options(2), grid);
        place[key::box_shape] = fig.equal_scale() ? value::box_like_data : value::box_like_cube;
        place[key::scene_color] = css(theme::dark.plot);
        layout[key::legend][key::marker_sizes] = value::constant; /* The sizes are corrected only for the 3D view. */
        return;
    }
    place[key::plot_color] = css(theme::dark.plot);
    place[key::x_axis][key::widen_margin] = true; /* Make room for long tick labels. */
    place[key::y_axis][key::widen_margin] = true;
    if (fig.equal_scale())
    {
        place[key::y_axis][key::same_scale_as] = key::x;
    }
}
} // namespace

object layout(const figure &fig)
{
    object result{{key::title, {{key::text, fig.title()}}},
                  {key::font, {{key::color, css(theme::dark.text)}}},
                  {key::page_color, css(theme::dark.frame)},
                  {key::show_legend, fig.legend_visible().value_or(true)}};
    add_axes(result, fig);
    return result;
}
} // namespace plots::plotly
