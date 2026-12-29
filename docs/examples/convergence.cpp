/** @file
 * Measure the order of three integration methods on an oscillator with a known solution.
 */
#include "plots/plotly.h"

#include <array>
#include <cmath>
#include <print>
#include <vector>

/// Position and velocity of an oscillator with x'' = -x.
using state = std::array<double, 2>;

state flow(const state &s)
{
    return {s[1], -s[0]};
}

state moved(const state &s, const state &slope, double h)
{
    return {s[0] + h * slope[0], s[1] + h * slope[1]};
}

state euler(const state &s, double h)
{
    return moved(s, flow(s), h);
}

state midpoint(const state &s, double h)
{
    return moved(s, flow(moved(s, flow(s), h / 2)), h);
}

state rk4(const state &s, double h)
{
    const auto k1 = flow(s), k2 = flow(moved(s, k1, h / 2)), k3 = flow(moved(s, k2, h / 2)), k4 = flow(moved(s, k3, h));
    return {s[0] + h / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]),
            s[1] + h / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])};
}

constexpr double end = 10;

/// Integrate from x = 1, v = 0 to the end and return the distance to the exact state.
double error(auto method, int steps)
{
    state s{1, 0};
    for (int i = 0; i < steps; ++i)
    {
        s = method(s, end / steps);
    }
    return std::hypot(s[0] - std::cos(end), s[1] + std::sin(end));
}

/// The slope between the third and the fourth step size, where neither rounding nor large steps matter.
double order(const std::vector<double> &errors)
{
    return std::log2(errors[2] / errors[3]);
}

int main()
{
    using namespace plots;

    std::vector<double> h, first, second, fourth;
    for (int steps = 50; steps <= 6400; steps *= 2)
    {
        h.push_back(end / steps);
        first.push_back(error(euler, steps));
        second.push_back(error(midpoint, steps));
        fourth.push_back(error(rk4, steps));
    }
    std::println("Measured order: Euler {:.2f}, midpoint {:.2f}, RK4 {:.2f}", order(first), order(second),
                 order(fourth));

    const style points{.width = 2, .marker = marker::circle, .marker_size = 4};
    const auto fig = figure::xy()
                         .title("Error after 10 s")
                         .line("Euler", h, first, points)
                         .line("Midpoint", h, second, points)
                         .line("RK4", h, fourth, points)
                         .loglog()
                         .xlabel("Step size (s)")
                         .ylabel("Error")
                         .yformat({.format = scientific, .digits = 0})
                         .legend({.position = bottom_right});
    plotly::save(fig, {.file = "convergence.html", .folder = "docs/plots", .window = {.hover = true}});
}
