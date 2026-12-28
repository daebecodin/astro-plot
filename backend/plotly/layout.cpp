/** @file
 * Describe the titles, axes, colors and legends of the panes, and how they react to the mouse.
 */
#include "backend/bounds.h"
#include "backend/palettes.h"
#include "backend/places.h"
#include "config/theme.h"
#include "detail/range_views.h"
#include "parts.h"
#include "schema.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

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

/// List the figures that move together along an axis, beginning with the one that the others follow.
std::vector<const figure *> linked_figures(const matrix &figures, const pane &place, std::size_t dimension)
{
    const auto &fig = place.fig;
    const bool shared = (dimension == 0 && figures.shares_x()) || (dimension == 1 && figures.shares_y());
    if (!shared || fig.spatial() || place.inset)
    {
        return {&fig};
    }
    auto linked = detail::flat_figures(figures);
    const bool turned = std::ranges::any_of(linked, [&](const figure &other) {
        return other.options(dimension).invert != fig.options(dimension).invert;
    });
    reject_used({{turned, "linked axes with different directions"}});
    return detail::to_vector(linked, [](const figure &other) { return &other; });
}

/// Leave some space on both sides of a range, so that no sample touches the edge of the plot.
limits with_margin(limits range)
{
    constexpr double margin = .05; /* Share of the range that stays free on each side. */
    const auto [lower, upper] = range;
    const double space = margin * (upper - lower);
    return {lower - space, upper + space};
}

/// Find the range of linked axes that shows every sample with a small margin. An explicit range wins.
std::optional<limits> whole_range(std::span<const figure *const> linked, std::size_t dimension)
{
    const bool log = detail::axis_of(*linked.front(), dimension).scaling == scale::logarithmic;
    limits bounds = detail::empty_range;
    for (const auto *fig : linked)
    {
        if (const auto &range = detail::axis_of(*fig, dimension).range)
        {
            return place(*range, log);
        }
        detail::extend_bounds(bounds, *fig, dimension);
    }
    return detail::shown_range(bounds, log).transform([&](limits range) { return with_margin(place(range, log)); });
}

/**
 * Find the visible range of linked axes, or return nothing to let Plotly fit the data.
 *
 * An animation needs room for the whole recording from the start, so that the view stands still. Plotly
 * would also cut off arrows, because it fits only the points where they begin, and make room for notes and
 * reference lines, which must not change the view.
 */
std::optional<limits> visible_range(std::span<const figure *const> linked, std::size_t dimension)
{
    const bool fits_itself = std::ranges::all_of(linked, [&](const figure *fig) {
        return !detail::axis_of(*fig, dimension).range && fig->times().empty() && !fig->has_arrows() &&
               fig->guides().empty() && fig->annotations().empty();
    });
    return fits_itself ? std::nullopt : whole_range(linked, dimension);
}

/**
 * Lengthen an axis until one unit is as long as on the other axes, as ImPlot3D does.
 *
 * box_scale() fixes the proportions of the box, so only the ranges can change. An explicit range stays.
 */
std::optional<limits> equal_unit_range(const figure &fig, std::size_t dimension)
{
    const std::array itself{&fig};
    const auto box = fig.box_scale();
    double units = 0; /* How many units of data fit into one length of the box. */
    for (const auto &[i, length] : detail::enumerate(box))
    {
        if (const auto range = whole_range(itself, i))
        {
            units = std::max(units, (range->upper - range->lower) / length);
        }
    }
    const auto range = whole_range(itself, dimension);
    if (!range || detail::axis_of(fig, dimension).range)
    {
        return range;
    }
    const double middle = std::midpoint(range->lower, range->upper), half = units * box[dimension] / 2;
    return limits{middle - half, middle + half};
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
        /* Without labels, Plotly writes the numbers. */
        if (const auto &labels = options.ticks->labels; !labels.empty())
        {
            result[key::tick_labels] = detail::to_vector(labels, plain_text);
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

object axis_layout(const matrix &figures, const pane &place, std::size_t dimension, const theme &colors)
{
    const auto &fig = place.fig;
    const auto &settings = detail::axis_of(fig, dimension);
    const auto &options = fig.options(dimension);
    const bool grid = fig.grid_visible();
    check_axis(settings, options);
    object result{{key::title, {{key::text, plain_text(settings.label)}}},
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
    const bool lengthen = fig.spatial() && fig.equal_scale() && has_own_box(fig);
    const auto range = lengthen ? equal_unit_range(fig, dimension)
                                : visible_range(linked_figures(figures, place, dimension), dimension);
    add_limits(result, range, settings, options);
    add_ticks(result, settings, options);
    return result;
}

/// Write a range as Plotly expects it.
object span_of(limits range)
{
    return {range.lower, range.upper};
}

object vector(double x, double y, double z)
{
    return {{key::x, x}, {key::y, y}, {key::z, z}};
}

/**
 * Place the viewer so that the plot opens from the same side as in ImPlot3D.
 *
 * ImPlot3D turns the plot by the azimuth around z and then tilts it toward the viewer by the elevation.
 * Plotly keeps the plot still and moves the viewer, so this is the opposite turn.
 */
object camera(view angles)
{
    constexpr double distance = 2;         /* Outside the box. Without perspective, the distance changes nothing. */
    constexpr double smallest_side = .001; /* Exactly above the plot, Plotly would not know where up is. */
    constexpr double radians = std::numbers::pi / 180;
    const double elevation = angles.elevation * radians, azimuth = angles.azimuth * radians;
    const double side = std::cos(elevation), up = side < 0 ? -1 : 1;
    const double reach = distance * up * std::max(std::abs(side), smallest_side);
    return {{key::eye, vector(-reach * std::sin(azimuth), -reach * std::cos(azimuth), distance * std::sin(elevation))},
            {key::up, vector(0, 0, up)},
            {key::projection, {{key::type, value::without_perspective}}}};
}

/// Describe the box of a 3D plot with its three axes.
object scene(const matrix &figures, const pane &place, const theme &colors)
{
    const auto &fig = place.fig;
    object result{{key::x_axis, axis_layout(figures, place, 0, colors)},
                  {key::y_axis, axis_layout(figures, place, 1, colors)},
                  {key::z_axis, axis_layout(figures, place, 2, colors)},
                  {key::box_shape, fig.equal_scale() ? value::box_like_data : value::box_like_cube},
                  {key::camera, camera(fig.initial_view())},
                  {key::background, css(place.inset ? colors.frame : colors.plot)}};
    if (has_own_box(fig))
    {
        const auto [x, y, z] = fig.box_scale();
        result[key::box_shape] = value::box_as_listed;
        result[key::box_lengths] = vector(x, y, z);
    }
    if (place.area)
    {
        result[key::area] = {{key::x, span_of(place.area->x)}, {key::y, span_of(place.area->y)}};
    }
    return result;
}

/// Add the axes of a flat plot. Linked ones follow the first flat pane.
void add_flat_axes(object &layout, const matrix &figures, std::span<const pane> panes, const pane &place,
                   const theme &colors)
{
    const auto &fig = place.fig;
    auto x = axis_layout(figures, place, 0, colors), y = axis_layout(figures, place, 1, colors);
    x[key::widen_margin] = true; /* Make room for long tick labels. */
    y[key::widen_margin] = true;
    if (fig.equal_scale())
    {
        y[key::same_scale_as] = place.id(key::x);
    }
    if (place.area)
    {
        constexpr int distance = 6; /* From the numbers to the label, in pixels. Panes have little space. */
        x[key::title][key::distance] = distance;
        y[key::title][key::distance] = distance;
        x.update({{key::area, span_of(place.area->x)}, {key::anchor, place.id(key::y)}});
        y.update({{key::area, span_of(place.area->y)}, {key::anchor, place.id(key::x)}});
    }
    if (place.inset)
    {
        /* All flat plots have the same background, so only a border sets the inset apart. */
        const object border{{key::show_border, true}, {key::border_color, css(colors.border)}, {key::both_sides, true}};
        x.update(border);
        y.update(border);
    }
    const auto &first = *std::ranges::find_if(panes, [](const pane &other) { return !other.fig.spatial(); });
    if (first.number != place.number && !place.inset)
    {
        if (figures.shares_x())
        {
            x[key::linked] = first.id(key::x);
        }
        if (figures.shares_y())
        {
            y[key::linked] = first.id(key::y);
        }
    }
    layout[place.id(key::x_axis)] = std::move(x);
    layout[place.id(key::y_axis)] = std::move(y);
    layout[key::plot_color] = css(colors.plot);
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

/// Describe the color scale that all fields of a pane share, with its bar at the side.
void add_colors(object &layout, const pane &place)
{
    const auto &fig = place.fig;
    const auto settings = fig.color_axis();
    if (!settings.range)
    {
        return;
    }
    const auto [lower, upper] = plotly::place(*settings.range, fig.log_colors());
    object bar{{key::title, {{key::text, plain_text(settings.label)}}}};
    add_color_ticks(bar, *settings.range, fig.color_format(), fig.log_colors());
    if (place.area)
    {
        const auto &[x, y] = *place.area;
        bar.update({{key::x, x.upper}, {key::y, std::midpoint(y.lower, y.upper)}, {key::length, y.upper - y.lower}});
    }
    layout[place.id(key::color_axis)] = {{key::color_scale, color_stops(fig.colormap())},
                                         {key::reversed_scale, fig.reversed()},
                                         {key::color_min, lower},
                                         {key::color_max, upper},
                                         {key::show_scale, fig.has_colorbar()},
                                         {key::color_bar, std::move(bar)}};
}

/// Find the place of a legend that covers the plot, as ImPlot draws it.
object legend_place(const region &plot, position corner, const theme &colors)
{
    constexpr std::array across{value::left, value::center, value::right};
    constexpr std::array upright{value::top, value::middle, value::bottom};
    const auto &[x, y] = plot;
    const auto [column, row] = detail::cell_of(corner);
    return {{key::x, std::lerp(x.lower, x.upper, column / 2.)},
            {key::y, std::lerp(y.upper, y.lower, row / 2.)},
            {key::anchor_x, across[column]},
            {key::anchor_y, upright[row]},
            {key::background, css(colors.legend)}};
}

/// Describe the settings of a legend. page.cpp adds the highlight.
object legend_look(const legend &options)
{
    const auto &[place, horizontal, interactive, highlight, background, border, padding, spacing, size] = options;
    constexpr legend usual;
    reject_used({{padding != usual.padding || spacing != usual.spacing, "legend padding and spacing"}});
    auto look = object::object();
    if (horizontal)
    {
        look[key::orientation] = value::in_a_row;
    }
    if (!interactive)
    {
        look.update({{key::entry_click, false}, {key::entry_double_click, false}});
    }
    if (background)
    {
        look[key::background] = css(*background);
    }
    if (border)
    {
        look.update({{key::frame_color, css(*border)}, {key::frame_width, 1}});
    }
    if (size)
    {
        look[key::font] = {{key::size, *size}};
    }
    return look;
}

/**
 * Add the legend of a pane, or the shared one.
 *
 * Panes have it in a corner. The only figure and a matrix have room beside the plot, which is the top right
 * place there. Any other place, and a row of entries, are inside the plot.
 */
void add_legend(object &layout, const matrix &figures, const pane &place, bool shared, const theme &colors)
{
    const auto &fig = place.fig;
    const auto &options = shared ? figures.legend_options() : fig.legend_options();
    const bool whole_page = shared || !place.area;
    auto look = object::object();
    if (fig.spatial())
    {
        look[key::marker_sizes] = value::constant; /* The sizes are corrected only for the 3D view. */
    }
    if (!whole_page)
    {
        look.update(legend_place(*place.area, detail::legend_corner(fig), colors));
        look[key::visible] = fig.legend_visible();
    }
    else if (options.position != position::top_right || options.horizontal)
    {
        look.update(legend_place({{0, 1}, {0, 1}}, options.position, colors));
    }
    else if (!shared && fig.has_colorbar() && fig.color_axis().range)
    {
        /* The bar takes the place of the legend, so the legend moves into the corner of the plot. */
        look.update({{key::x, .99}, {key::anchor_x, value::right}, {key::background, css(colors.legend)}});
    }
    look.update(legend_look(options));
    if (!look.empty())
    {
        layout[shared ? key::legend : place.id(key::legend)].update(look);
    }
}

/// Write the title of a pane above it. Plotly has only one title for the whole page.
object pane_title(const pane &place, const theme &colors)
{
    constexpr int size = 15;
    const auto &[x, y] = *place.area;
    return {{key::text, plain_text(place.fig.title())},
            {key::font, {{key::color, css(colors.title)}, {key::size, size}}},
            {key::show_arrow, false},
            {key::relative_x, value::page},
            {key::relative_y, value::page},
            {key::x, std::midpoint(x.lower, x.upper)},
            {key::y, y.upper},
            {key::anchor_x, value::center},
            {key::anchor_y, value::bottom}};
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
void add_input(object &layout, const pane &place, const window &settings)
{
    const bool spatial = place.fig.spatial();
    auto &target = spatial ? layout[place.id(key::scene)] : layout;
    target[key::drag_mode] = drag_mode(settings, spatial);
    target[key::hover_mode] = settings.hover ? object(value::closest) : object(false);
}

/// Use the same space on all sides, plus some at the top for the toolbar.
object margins(float space, float toolbar = 0)
{
    return {{"l", space}, {"r", space}, {"t", space + toolbar}, {"b", space}};
}

/// Check whether nothing is drawn around the data. Plotly would still leave room for a title and labels.
bool only_data(const figure &fig)
{
    const bool labels = !fig.xaxis().label.empty() || !fig.yaxis().label.empty() ||
                        (fig.spatial() && !fig.zaxis().label.empty());
    return fig.title().empty() && !labels && !fig.ticks_visible() && !fig.legend_visible() && !fig.has_colorbar();
}
} // namespace

object layout(const matrix &figures, std::span<const pane> panes, const window &settings)
{
    const auto &colors = settings.theme;
    const auto &front = panes.front();
    const bool alone = !front.area, shared = figures.shared_legend();
    object result{{key::font, {{key::color, css(colors.text)}}},
                  {key::page_color, css(colors.frame)},
                  {key::hover_label, {{key::background, css(colors.tooltip)}}},
                  {key::show_legend, !alone || shared || front.fig.legend_visible()}};
    if (!settings.font.empty())
    {
        result[key::font][key::font_family] = value::page_font;
    }
    if (alone)
    {
        result[key::title] = {{key::text, plain_text(front.fig.title())},
                              {key::font, {{key::color, css(colors.title)}}}};
    }
    if (!alone)
    {
        constexpr float toolbar = 24; /* The height of Plotly's buttons in pixels. */
        result[key::margin] = margins(colors.padding, settings.toolbar ? toolbar : 0);
    }
    else if (only_data(front.fig))
    {
        result[key::margin] = margins(colors.padding);
    }
    for (const auto &place : panes)
    {
        if (place.fig.spatial())
        {
            result[place.id(key::scene)] = scene(figures, place, colors);
        }
        else
        {
            add_flat_axes(result, figures, panes, place, colors);
        }
        add_colors(result, place);
        add_legend(result, figures, place, shared && !place.inset, colors);
        add_input(result, place, settings);
        if (place.area && !place.fig.title().empty())
        {
            result[key::notes].push_back(pane_title(place, colors));
        }
        for (auto &note : notes(place))
        {
            auto &target = place.fig.spatial() ? result[place.id(key::scene)] : result;
            target[key::notes].push_back(std::move(note));
        }
    }
    if (auto lines = reference_lines(panes, shared); !lines.empty())
    {
        result[key::shapes] = std::move(lines);
    }
    return result;
}
} // namespace plots::plotly
