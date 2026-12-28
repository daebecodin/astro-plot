/** @file
 * Turn a figure into the data and layout that Plotly draws.
 */
#include "parts.h"
#include "plots/plotly.h"
#include "schema.h"

namespace plots::plotly
{
namespace
{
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
                 {fig.legend_options() != legend{}, "legend settings"}});
}
} // namespace

std::string json(const figure &fig)
{
    check_figure(fig);
    return object{{key::data, traces(fig)}, {key::layout, layout(fig)}}.dump();
}
} // namespace plots::plotly
