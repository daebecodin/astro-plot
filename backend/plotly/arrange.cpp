/** @file
 * Divide the page among the figures and their insets.
 */
#include "backend/places.h"
#include "config/theme.h"
#include "detail/range_views.h"
#include "parts.h"

#include <algorithm>
#include <vector>

namespace plots::plotly
{
namespace
{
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
    const auto [column, row] = detail::cell_of(corner);
    const auto move = [&](double length, int step) {
        return space + (length * (1 - share) - 2 * space) * step / 2;
    };
    return {x.lower * page_width + move(width, column), (1 - y.upper) * page_height + move(height, row),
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
} // namespace plots::plotly
