/** @file
 * Phase portrait of a pendulum: the flow as arrows, and orbits on both sides of the separatrix.
 */
#include "plots/plotly.h"

#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>
#include <vector>

/// The state of the pendulum, or its rate of change: angle and angular velocity, with g/l = 1.
using state = std::array<double, 2>;

state flow(const state &s)
{
    const auto &[angle, rate] = s;
    return {rate, -std::sin(angle)};
}

state moved(const state &s, const state &slope, double h)
{
    return {s[0] + h * slope[0], s[1] + h * slope[1]};
}

/// One step of the classical Runge-Kutta method.
state step(const state &s, double h)
{
    const auto k1 = flow(s), k2 = flow(moved(s, k1, h / 2)), k3 = flow(moved(s, k2, h / 2)), k4 = flow(moved(s, k3, h));
    return {s[0] + h / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]),
            s[1] + h / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])};
}

/// Follow the pendulum until it leaves the picture or the time is over.
std::pair<std::vector<double>, std::vector<double>> follow(state s)
{
    std::vector<double> angle, rate;
    for (int i = 0; i <= 2000 && std::abs(s[0]) <= 4.5; ++i)
    {
        angle.push_back(s[0]);
        rate.push_back(s[1]);
        s = step(s, .01);
    }
    return {angle, rate};
}

int main()
{
    using namespace plots;
    using std::numbers::pi;

    std::vector<double> x, y, u, v;
    for (double angle = -4.4; angle <= 4.41; angle += .4)
    {
        for (double rate = -2.8; rate <= 2.81; rate += .4)
        {
            const auto [du, dv] = flow({angle, rate});
            x.push_back(angle);
            y.push_back(rate);
            u.push_back(du);
            v.push_back(dv);
        }
    }

    auto fig = figure::xy()
                   .title("Phase portrait of a pendulum")
                   .quiver({.label = "Flow", .x = x, .y = y, .u = u, .v = v})
                   .style({.color = gray, .opacity = .6f});
    for (const double release : {.5, 1.2, 2., 2.8})
    {
        const auto [angle, rate] = follow({release, 0});
        fig = std::move(fig).line(std::format("Swings from {} rad", release), angle, rate, {.width = 2});
    }
    for (const double sign : {1., -1.})
    {
        std::vector<double> angle, rate; // the separatrix, rate = 2 cos(angle / 2)
        for (double at = -pi; at <= pi; at += pi / 100)
        {
            angle.push_back(at);
            rate.push_back(sign * 2 * std::cos(at / 2));
        }
        const auto name = sign > 0 ? "Separatrix, upper" : "Separatrix, lower";
        fig = std::move(fig).line(name, angle, rate, {.color = red, .width = 3, .pattern = pattern::dashed});
        const auto [over, speed] = follow({-sign * 4.5, sign * 2.2});
        fig = std::move(fig).line(sign > 0 ? "Rotates forward" : "Rotates backward", over, speed, {.width = 2});
    }
    fig = std::move(fig).xlabel("Angle (rad)").ylabel("Angular velocity").xlim(-4.6, 4.6).ylim(-3, 3);
    plotly::save(fig, {.file = "pendulum.html", .folder = "docs/plots", .window = {.hover = true}});
}
