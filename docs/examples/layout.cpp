/** @file
 * Two plots with a shared time axis, one legend and an inset. The data are two damped oscillators.
 */
#include "plots/plotly.h"

#include <cmath>
#include <vector>

int main()
{
    using namespace plots;

    std::vector<double> t, weak_x, strong_x, weak_v, strong_v;
    const auto add = [](double time, double damping, auto &position, auto &velocity) {
        const double size = std::exp(-damping * time); // x = exp(-d t) cos(t)
        position.push_back(size * std::cos(time));
        velocity.push_back(-size * (std::sin(time) + damping * std::cos(time)));
    };
    for (int i = 0; i <= 600; ++i)
    {
        t.push_back(i * .05);
        add(t.back(), .05, weak_x, weak_v);
        add(t.back(), .2, strong_x, strong_v);
    }

    const series time("Time", t, "s");
    const style weak{.color = cyan, .width = 2}, strong{.color = orange, .width = 2};
    const auto position = figure::xy()
                              .line(time, series("Weak damping", weak_x, "m", weak))
                              .line(time, series("Strong damping", strong_x, "m", strong))
                              .title("")
                              .ylabel("Position (m)");
    const auto closer = figure::xy()
                            .line("Strong damping", t, strong_x, strong)
                            .xlim(12, 24)
                            .ylim(-.1, .1)
                            .title("")
                            .xlabel("")
                            .ylabel("")
                            .legend(false);
    const auto velocity = figure::xy()
                              .line(time, series("Weak damping", weak_v, "m/s", weak))
                              .line(time, series("Strong damping", strong_v, "m/s", strong))
                              .title("")
                              .ylabel("Velocity (m/s)")
                              .ylim(-1, 1.8)
                              .inset(closer, {.position = position::top_right, .share = .3});

    plotly::save(matrix({{position}, {velocity}}).sharex().legend(), {.file = "layout.html", .folder = "docs/plots"});
}
