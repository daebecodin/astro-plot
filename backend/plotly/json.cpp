/** @file
 * Turn a figure into the data and layout that Plotly draws.
 */
#include "parts.h"
#include "plots/plotly.h"
#include "schema.h"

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

/// Describe the clock of an animated figure for the script in the page.
object playback(const figure &fig)
{
    const auto &[name, unit] = fig.clock().labels();
    return {{"times", fig.times()},
            {"seconds", fig.duration()},
            {"clock", name.empty() ? "t" : name},
            {"unit", unit}};
}
} // namespace

std::string json(const figure &fig, const window &settings)
{
    check_figure(fig);
    object plot{{key::data, traces(fig, settings.theme)},
                {key::layout, layout(fig, settings)},
                {key::config, config(settings)}};
    if (!fig.times().empty())
    {
        plot[key::playback] = playback(fig);
    }
    return plot.dump();
}
} // namespace plots::plotly
