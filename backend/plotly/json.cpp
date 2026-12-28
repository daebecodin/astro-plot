/** @file
 * Turn figures into the data and layout that Plotly draws.
 */
#include "parts.h"
#include "plots/plotly.h"
#include "schema.h"

#include <algorithm>
#include <span>
#include <string>
#include <vector>

namespace plots::plotly
{
namespace
{
void check_figure(const figure &fig)
{
    detail::throw_if(fig.lines().empty(), "Add a series to each figure");
    constexpr std::array<double, 3> cube{1, 1, 1};
    reject_used({{!fig.annotations().empty(), "annotations"},
                 {!fig.guides().empty(), "reference lines and planes"},
                 {fig.focus().has_value(), "focus()"},
                 {fig.box_scale() != cube, "box_scale()"},
                 {fig.initial_view() != view{}, "a start view"},
                 {fig.legend_options() != legend{}, "legend settings"}});
    for (const auto &inset : fig.insets())
    {
        /* Plotly draws every 3D plot in front of the flat ones. */
        reject_used({{fig.spatial() && !inset.content->spatial(), "a 2D inset in a 3D plot"}});
        check_figure(*inset.content);
    }
}

/// List the toolbar buttons for what the window does not allow. A name covers its 2D and 3D buttons.
std::vector<std::string> hidden_buttons(const window &settings)
{
    std::vector<std::string> names;
    if (!settings.zoom)
    {
        names.insert(names.end(), {"zoom", "zoomIn", "zoomOut", "autoScale"});
    }
    if (!settings.pan)
    {
        names.emplace_back("pan");
    }
    if (!settings.rotate)
    {
        names.insert(names.end(), {"orbitRotation", "tableRotation"});
    }
    return names;
}

/// Set what the reader can do with the page.
object config(const window &settings)
{
    return {{key::follow_size, true},
            {key::toolbar, settings.toolbar},
            {key::hidden_buttons, hidden_buttons(settings)},
            {key::upload_button, false},
            {key::wheel_zoom, settings.zoom},
            {key::double_click, settings.zoom ? value::reset_or_fit : value::reset},
            {key::axis_handles, settings.zoom && settings.pan}};
}

/// Collect the clocks for the script in the page. Panes with the same recording share one.
object add_clocks(std::span<pane> panes)
{
    auto clocks = object::array();
    for (auto &place : panes)
    {
        const auto &fig = place.fig;
        if (fig.times().empty())
        {
            continue;
        }
        const auto &[name, unit] = fig.clock().labels();
        object clock{{"times", fig.times()},
                     {"seconds", fig.duration()},
                     {"name", name.empty() ? "t" : name},
                     {"unit", unit}};
        const auto same = std::ranges::find(clocks, clock);
        place.clock = same - clocks.begin();
        if (same == clocks.end())
        {
            clocks.push_back(std::move(clock));
        }
    }
    return clocks;
}
} // namespace

std::string json(const matrix &figures, const window &settings)
{
    detail::throw_if(!figures.size(), "Add a figure before displaying a matrix");
    reject_used({{figures.legend_options() != legend{}, "legend settings"}});
    std::ranges::for_each(figures.figures(), check_figure);
    auto panes = arrange(figures, settings.theme);
    auto clocks = add_clocks(panes);
    object plot{{key::data, traces(panes, figures.shared_legend(), settings.theme)},
                {key::layout, layout(figures, panes, settings)},
                {key::config, config(settings)}};
    if (!clocks.empty())
    {
        plot[key::playback] = {{"clocks", std::move(clocks)}};
    }
    return plot.dump();
}
} // namespace plots::plotly
