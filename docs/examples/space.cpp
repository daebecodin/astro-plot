/** @file
 * A 3D figure: an inclined orbit, a reference plane and points whose size and color show the height.
 */
#include "plots/plotly.h"

#include <cmath>
#include <numbers>
#include <vector>

int main()
{
    using namespace plots;

    constexpr double inclination = std::numbers::pi / 6;
    std::vector<double> x, y, z;
    for (int i = 0; i <= 72; ++i)
    {
        const double angle = 2 * std::numbers::pi * i / 72;
        x.push_back(std::cos(angle));
        y.push_back(std::sin(angle) * std::cos(inclination));
        z.push_back(std::sin(angle) * std::sin(inclination));
    }

    const series height("Height", z, "AU");
    const auto fig = figure::xyz({.elevation = 25, .azimuth = -60})
                         .title("Orbit with an inclination of 30 degrees")
                         .line("Orbit", x, y, z, {.color = gray, .width = 2})
                         .scatter("Positions", x, y, z)
                         .color_by(height)
                         .size_by(height, {.small = 2, .large = 7})
                         .colormap(plasma)
                         .colorbar()
                         .xyplane({.at = 0, .style = {.color = cyan, .opacity = .15f}})
                         .xlabel("x (AU)")
                         .ylabel("y (AU)")
                         .zlabel("z (AU)")
                         .equal();
    plotly::save(fig, {.file = "space.html", .folder = "docs/plots", .window = {.hover = true}});
}
