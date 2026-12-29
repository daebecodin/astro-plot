/** @file
 * An eccentric orbit, colored by speed. The body is fastest where it is closest to the star.
 */
#include "plots/plotly.h"

#include <cmath>
#include <numbers>
#include <vector>

int main()
{
    using namespace plots;

    constexpr double a = 1, e = .6; // semi-major axis in AU, eccentricity
    constexpr double mean_speed = 29.78; // km/s, of a circular orbit at 1 AU around the Sun

    std::vector<double> x, y, v;
    for (int i = 0; i <= 240; ++i)
    {
        const double angle = 2 * std::numbers::pi * i / 240; // eccentric anomaly
        const double r = a * (1 - e * std::cos(angle));
        x.push_back(a * (std::cos(angle) - e));
        y.push_back(a * std::sqrt(1 - e * e) * std::sin(angle));
        v.push_back(mean_speed * std::sqrt(2 / r - 1 / a)); // vis-viva equation
    }

    const series speed("Speed", v, "km/s");
    const auto fig = figure::xy()
                         .title("Orbit with eccentricity 0.6")
                         .line("Orbit", x, y)
                         .style({.width = 4})
                         .color_by(speed)
                         .colormap(viridis)
                         .colorbar()
                         .scatter("Star", std::vector{0.}, std::vector{0.})
                         .style({.color = orange, .marker = marker::star, .marker_size = 9})
                         .xlabel("x (AU)")
                         .ylabel("y (AU)")
                         .equal();
    plotly::save(fig, {.file = "color.html", .folder = "docs/plots", .window = {.hover = true}});
}
