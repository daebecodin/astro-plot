/** @file
 * Play an orbit and its distance on one clock.
 */
#include "plots/plotly.h"

#include <cmath>
#include <numbers>
#include <vector>

/// Solve Kepler's equation E - e sin(E) = M with Newton's method.
double eccentric_anomaly(double mean, double e)
{
    double angle = mean;
    for (int i = 0; i < 10; ++i)
    {
        angle -= (angle - e * std::sin(angle) - mean) / (1 - e * std::cos(angle));
    }
    return angle;
}

int main()
{
    using namespace plots;

    constexpr double e = .6;
    std::vector<double> t, x, y, r;
    for (int i = 0; i <= 400; ++i)
    {
        const double years = 2. * i / 400;
        const double angle = eccentric_anomaly(2 * std::numbers::pi * years, e);
        t.push_back(years);
        x.push_back(std::cos(angle) - e);
        y.push_back(std::sqrt(1 - e * e) * std::sin(angle));
        r.push_back(1 - e * std::cos(angle));
    }

    const series time("Time", t, "yr");
    const auto orbit = figure::xy()
                           .title("Orbit")
                           .line("Planet", x, y)
                           .xlabel("x (AU)")
                           .ylabel("y (AU)")
                           .equal()
                           .animate({.time = time, .seconds = 8});
    const auto distance = figure::xy().line(time, series("Distance", r, "AU")).animate({.time = time, .seconds = 8});

    plotly::save(matrix({{orbit, distance}}),
                 {.file = "animation.html", .folder = "docs/plots", .window = {.playback = true}});
}
