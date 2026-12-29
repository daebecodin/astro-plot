/** @file
 * Log axes, a reference line and a note, on the error of two rules for the integral of sin(x) from 0 to pi.
 */
#include "plots/plotly.h"

#include <cmath>
#include <numbers>
#include <vector>

/// Integrate sin(x) from 0 to pi with n trapezoids.
double trapezoid(int n)
{
    const double h = std::numbers::pi / n;
    double sum = 0;
    for (int i = 1; i < n; ++i)
    {
        sum += std::sin(i * h);
    }
    return h * sum;
}

int main()
{
    using namespace plots;

    std::vector<double> intervals, second_order, fourth_order;
    for (int n = 4; n <= 512; n *= 2)
    {
        intervals.push_back(n);
        second_order.push_back(std::abs(trapezoid(n) - 2));
        fourth_order.push_back(std::abs((4 * trapezoid(n) - trapezoid(n / 2)) / 3 - 2)); // Simpson's rule
    }

    const style points{.width = 2, .marker = marker::circle, .marker_size = 4};
    const auto fig = figure::xy()
                         .line("Trapezoid", intervals, second_order, points)
                         .line("Simpson", intervals, fourth_order, points)
                         .loglog()
                         .title("Error of two integration rules")
                         .xlabel("Intervals")
                         .ylabel("Absolute error")
                         .yformat({.format = scientific, .digits = 0})
                         .hline({.at = 1e-6, .label = "Goal", .style = {.color = gray, .pattern = pattern::dashed}})
                         .annotate({.text = "Below the goal with 64 intervals", .x = 64, .y = fourth_order[4],
                                    .style = {.offset = {-40, 50}, .arrow = true}});
    plotly::save(fig, {.file = "axes.html", .folder = "docs/plots", .window = {.hover = true}});
}
