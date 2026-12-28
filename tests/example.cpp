/** @file
 * Animate two curves and a helix on a shared clock.
 */
#include "plots/implot.h"
#include <cmath>
#include <numbers>
#include <vector>

/// Show a standalone figure using numerical samples.
int main()
{
    std::vector<double> t, x, y;
    for (int i = 0; i <= 500; ++i)
    {
        const double u = i * .025;
        t.push_back(u);
        x.push_back(std::cos(u));
        y.push_back(std::sin(u));
    }

    const plots::series time("Time", t, "s");
    const auto warm = plots::style()
                          .color(plots::rgb(255, 120, 40))
                          .width(2)
                          .pattern(plots::pattern::dashed)
                          .marker(plots::marker::diamond, 5)
                          .marker_every(25)
                          .marker_width(1.5f)
                          .hollow();
    const auto cool = plots::style()
                          .color(plots::cyan)
                          .width(2)
                          .opacity(.9f)
                          .pattern(plots::pattern::dashdot)
                          .marker(plots::marker::star, 6)
                          .marker_every(40)
                          .marker_offset(10)
                          .marker_fill(plots::white);
    const plots::series sine("sin(t)", y, warm), cosine("cos(t)", x, cool);
    const auto waves = plots::group("Amplitude", {sine, cosine});
    const auto guide = plots::style().pattern(plots::pattern::dotted).color(plots::gray);
    auto wave = plots::figure::xy()
                    .line(time, waves)
                    .ylim(-1.1, 1.1)
                    .hline(0, "Zero", guide)
                    .vline(2 * std::numbers::pi, "One period", guide)
                    .yformat(plots::format::fixed, 1)
                    .animate(time);

    const auto dots = plots::style().marker(plots::marker::diamond, 3);
    const auto curve = plots::scatter("Curve", x, y, t, dots).color_by(time).size_by(time, {.small = 2, .large = 5});
    auto helix = plots::figure::xyz()
                     .title("Helix")
                     .equal()
                     .xyplane(0, plots::style().color(plots::blue).opacity(.12f))
                     .scatter(curve)
                     .colormap(plots::viridis)
                     .colorbar()
                     .animate(time)
                     .focus("Curve", 3);
    plots::implot::show(plots::matrix({wave, helix}), {.playback = true, .toolbar = true, .hover = true});
}
