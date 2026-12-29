/** @file
 * Dash patterns and markers, one curve for each.
 */
#include "plots/plotly.h"

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

int main()
{
    using namespace plots;

    const std::array looks{
        std::pair{"solid, circle", style{.width = 2, .pattern = pattern::solid, .marker = marker::circle}},
        std::pair{"dashed, square", style{.width = 2, .pattern = pattern::dashed, .marker = marker::square}},
        std::pair{"dotted, diamond", style{.width = 2, .pattern = pattern::dotted, .marker = marker::diamond}},
        std::pair{"dashdot, star", style{.width = 2, .pattern = pattern::dashdot, .marker = marker::star}},
        std::pair{"long_dash, up", style{.width = 2, .pattern = pattern::long_dash, .marker = marker::up}},
        std::pair{"none, hexagon", style{.pattern = pattern::none, .marker = marker::hexagon}},
    };

    auto fig = figure::xy().title("Patterns and markers").xlabel("").ylabel("");
    for (std::size_t row = 0; row < looks.size(); ++row)
    {
        std::vector<double> x, y;
        for (int i = 0; i <= 120; ++i)
        {
            x.push_back(i * .1);
            y.push_back(.3 * std::sin(x.back()) - static_cast<double>(row));
        }
        const auto &[name, look] = looks[row];
        fig = std::move(fig).line(name, x, y, look).style({.marker_size = 5, .marker_every = 12});
    }
    plotly::save(fig, {.file = "styles.html", .folder = "docs/plots"});
}
