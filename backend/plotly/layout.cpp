/** @file
 * Place the figures on the page and describe their titles, axes, colors and legends.
 */
#include "backend/bounds.h"
#include "backend/legend_corner.h"
#include "backend/palettes.h"
#include "config/theme.h"
#include "parts.h"
#include "schema.h"

#include <algorithm>
#include <array>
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

const axis &axis_of(const figure &fig, std::size_t dimension)
{
    return dimension == 0 ? fig.xaxis() : dimension == 1 ? fig.yaxis() : fig.zaxis();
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
    std::vector<const figure *> result;
    for (const auto &other : figures.figures())
    {
        if (!other.spatial())
        {
            reject_used({{other.options(dimension).invert != fig.options(dimension).invert,
                          "linked axes with different directions"}});
            result.push_back(&other);
        }
    }
    return result;
}

bool has_arrows(const figure &fig)
{
    return std::ranges::any_of(fig.styles(), [](const auto &item) { return item.arrows != nullptr; });
}

/**
 * Find the visible range of linked axes, or return nothing to let Plotly fit the data.
 *
 * An animation needs room for the whole recording from the start, so that the view stands still. Plotly
 * would also cut off arrows, because it fits only the points where they begin.
 */
std::optional<limits> visible_range(std::span<const figure *const> linked, std::size_t dimension)
{
    const bool log = axis_of(*linked.front(), dimension).scaling == scale::logarithmic;
    bool fits_itself = true;
    limits bounds = detail::empty_range;
    for (const auto *fig : linked)
    {
        if (const auto &range = axis_of(*fig, dimension).range)
        {
            return place(*range, log);
        }
        fits_itself = fits_itself && fig->times().empty() && !has_arrows(*fig);
        detail::extend_bounds(bounds, *fig, dimension);
    }
    if (fits_itself)
    {
        return std::nullopt;
    }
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

object axis_layout(const matrix &figures, const pane &place, std::size_t dimension, const theme &colors)
{
    const auto &fig = place.fig;
    const auto &settings = axis_of(fig, dimension);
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
    add_limits(result, visible_range(linked_figures(figures, place, dimension), dimension), settings, options);
    add_ticks(result, settings, options);
    return result;
}

/// Write a range as Plotly expects it.
object span_of(limits range)
{
    return {range.lower, range.upper};
}

/// Describe the box of a 3D plot with its three axes.
object scene(const matrix &figures, const pane &place, const theme &colors)
{
    const auto &fig = place.fig;
    object result{{key::x_axis, axis_layout(figures, place, 0, colors)},
                  {key::y_axis, axis_layout(figures, place, 1, colors)},
                  {key::z_axis, axis_layout(figures, place, 2, colors)},
                  {key::box_shape, fig.equal_scale() ? value::box_like_data : value::box_like_cube},
                  {key::background, css(place.inset ? colors.frame : colors.plot)}};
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
    object bar{{key::title, {{key::text, settings.label}}}};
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

/// Put the legend of each pane into its corner. The only figure and a shared legend use the side of the page.
void add_legend(object &layout, const pane &place, bool shared, const theme &colors)
{
    const auto &fig = place.fig;
    auto look = object::object();
    if (fig.spatial())
    {
        look[key::marker_sizes] = value::constant; /* The sizes are corrected only for the 3D view. */
    }
    if (!shared && place.area)
    {
        constexpr std::array across{value::left, value::center, value::right};
        constexpr std::array upright{value::top, value::middle, value::bottom};
        const auto &[x, y] = *place.area;
        const auto slot = std::to_underlying(detail::legend_corner(fig));
        const auto column = slot % 3, row = slot / 3;
        look.update({{key::x, std::lerp(x.lower, x.upper, column / 2.)},
                     {key::y, std::lerp(y.upper, y.lower, row / 2.)},
                     {key::anchor_x, across[column]},
                     {key::anchor_y, upright[row]},
                     {key::background, css(colors.legend)},
                     {key::visible, fig.legend_visible()}});
    }
    else if (!shared && fig.has_colorbar() && fig.color_axis().range)
    {
        /* The bar takes the place of the legend, so the legend moves into the corner of the plot. */
        look.update({{key::x, .99}, {key::anchor_x, value::right}, {key::background, css(colors.legend)}});
    }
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
    return {{key::text, place.fig.title()},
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

/** The page size in pixels for which the space between the panes is right. Plotly wants shares, not pixels. */
struct typical_page
{
    static constexpr double width = 1100, height = 720;
};

/** The space around a plot that its title, labels and numbers need, in pixels. */
struct frame
{
    double left{}, right{}, top{}, bottom{};

    explicit frame(const figure &fig)
    {
        constexpr double title = 28, color_bar = 95;
        top = fig.title().empty() ? 0 : title;
        right = fig.has_colorbar() ? color_bar : 0;
        if (fig.spatial())
        {
            return; /* The numbers of a 3D plot are inside its box. */
        }
        constexpr double x_numbers = 24, y_numbers = 44, label = 26;
        constexpr double overhang = 10; /* The last numbers reach over the end of their axis by half their size. */
        if (fig.ticks_visible())
        {
            left += y_numbers;
            bottom += x_numbers;
            top = std::max(top, overhang);
            right += overhang;
        }
        left += fig.yaxis().label.empty() ? 0 : label;
        bottom += fig.xaxis().label.empty() ? 0 : label;
    }
};

/** A part of the page in pixels. Y grows downward from the top, as on a screen. */
struct pixels
{
    double left, top, width, height;
};

/// Place a plot into its part of the page and leave room for what is written around it.
region plot_region(const figure &fig, const pixels &part, double page_width, double page_height)
{
    const frame space(fig);
    const auto &[left, top, width, height] = part;
    const limits x{left + space.left, left + width - space.right}, y{top + space.top, top + height - space.bottom};
    detail::throw_if(x.lower >= x.upper || y.lower >= y.upper, "Not enough space for all panes on one page");
    return {{x.lower / page_width, x.upper / page_width}, {1 - y.upper / page_height, 1 - y.lower / page_height}};
}

/// Find the part of a plot that an inset fills, with some space to the edges.
pixels inset_part(const inset_target &inset, const region &plot, double page_width, double page_height, double space)
{
    const auto &[x, y] = plot;
    const auto &[corner, share] = inset.options;
    const double width = (x.upper - x.lower) * page_width, height = (y.upper - y.lower) * page_height;
    const auto slot = std::to_underlying(corner);
    const auto move = [&](double length, int step) {
        return space + (length * (1 - share) - 2 * space) * step / 2;
    };
    return {x.lower * page_width + move(width, slot % 3), (1 - y.upper) * page_height + move(height, slot / 3),
            width * share, height * share};
}
} // namespace

std::vector<pane> arrange(const matrix &figures, const theme &colors)
{
    const auto &all = figures.figures();
    if (figures.capacity() == 1 && all.front().insets().empty())
    {
        return {{all.front(), 1}};
    }
    const double width = typical_page::width - 2 * colors.padding, height = typical_page::height - 2 * colors.padding;
    const double gap = figures.spacing().value_or(colors.spacing);
    std::vector<pane> result;
    const auto add = [&](const figure &fig, const pixels &part, bool inset) {
        result.push_back({fig, result.size() + 1, plot_region(fig, part, width, height), {}, inset});
    };
    for (const auto &[i, fig] : detail::enumerate(all))
    {
        /* Panes and gaps together fill the page, as in the ImPlot window. */
        const auto [left, top, w, h] = detail::placement(figures, i);
        const double across = width + gap, down = height + gap;
        add(fig, {left * across, top * down, w * across - gap, h * down - gap}, false);
    }
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        for (const auto &inset : all[i].insets())
        {
            const auto plot = *result[i].area; /* A copy, because adding a pane can move the others. */
            add(*inset.content, inset_part(inset, plot, width, height, colors.padding), true);
        }
    }
    return result;
}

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
        result[key::title] = {{key::text, front.fig.title()}, {key::font, {{key::color, css(colors.title)}}}};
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
        add_legend(result, place, shared && !place.inset, colors);
        add_input(result, place, settings);
        if (place.area && !place.fig.title().empty())
        {
            result[key::notes].push_back(pane_title(place, colors));
        }
    }
    return result;
}
} // namespace plots::plotly
