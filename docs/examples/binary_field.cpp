/** @file
 * The gravity of two orbiting stars on a grid, as an animated vector field.
 */
#include "plots/plotly.h"

#include <cmath>
#include <numbers>
#include <vector>

struct vec2
{
    double x, y;
};

/// The pull of a star with G m = 0.5 on a unit mass, softened to stay finite at the star.
vec2 pull(vec2 star, vec2 at)
{
    constexpr double gm = .5, softening = .05;
    const double dx = star.x - at.x, dy = star.y - at.y;
    const double d2 = dx * dx + dy * dy + softening * softening;
    const double scale = gm / (d2 * std::sqrt(d2));
    return {scale * dx, scale * dy};
}

int main()
{
    using namespace plots;

    constexpr int frames = 120, half = 8; // a grid of 17 x 17 points
    constexpr double spacing = .2;

    std::vector<vec2> grid;
    for (int i = -half; i <= half; ++i)
    {
        for (int j = -half; j <= half; ++j)
        {
            grid.push_back({i * spacing, j * spacing});
        }
    }

    std::vector<double> time, xa, ya, xb, yb, strength;
    std::vector<vec2> field;
    for (int frame = 0; frame <= frames; ++frame)
    {
        const double t = 2 * std::numbers::pi * frame / frames; // one period, with G M = 1 and separation 1
        const vec2 a{.5 * std::cos(t), .5 * std::sin(t)}, b{-a.x, -a.y};
        time.push_back(t);
        xa.push_back(a.x);
        ya.push_back(a.y);
        xb.push_back(b.x);
        yb.push_back(b.y);
        for (const auto &point : grid)
        {
            const auto [ax, ay] = pull(a, point);
            const auto [bx, by] = pull(b, point);
            field.push_back({ax + bx, ay + by});
            strength.push_back(std::hypot(ax + bx, ay + by));
        }
    }

    const auto fig = figure::xy()
                         .title("Gravity of a circular binary")
                         .quiver({.label = "Gravity", .time = time, .positions = grid, .vectors = field})
                         .color_by({"Acceleration", strength})
                         .logcolor()
                         .colorbar()
                         .line("Star A", xa, ya, {.color = orange, .width = 2})
                         .line("Star B", xb, yb, {.color = red, .width = 2})
                         .xlabel("x")
                         .ylabel("y")
                         .equal()
                         .animate({.time = time, .seconds = 8});
    plotly::save(fig, {.file = "binary_field.html", .folder = "docs/plots", .window = {.playback = true}});
}
