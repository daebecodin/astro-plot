/** @file
 * Energies of a mass on a spring. The names and units of the series label the figure.
 */
#include "plots/plotly.h"

#include <cmath>
#include <vector>

int main()
{
    using namespace plots;

    std::vector<double> t, k, u, e;
    for (int i = 0; i <= 200; ++i)
    {
        const double time = i * .05;
        const double x = std::cos(time), v = -std::sin(time); // mass 1 kg, stiffness 1 N/m
        t.push_back(time);
        k.push_back(v * v / 2);
        u.push_back(x * x / 2);
        e.push_back(k.back() + u.back());
    }

    const series time("Time", t, "s");
    const series kinetic("Kinetic", k, "J");
    const series potential("Potential", u, "J");
    const series total("Total", e, "J", {.pattern = pattern::dashed});

    const auto fig = figure::xy().line(time, group("Energy", {kinetic, potential, total}));
    plotly::save(fig, {.file = "energy.html", .folder = "docs/plots", .window = {.hover = true}});
}
