/** @file
 * Screen and view geometry shared by the plot renderers.
 */
#pragma once

#include "backend/arrowhead.h"
#include "config/axis.h"
#include "config/defaults.h"
#include "config/legend.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <imgui.h>
#include <numbers>
#include <utility>

namespace plots::detail
{
/** A rectangle in screen pixels. Y grows downward, so the origin is the top left corner. */
struct viewport
{
    ImVec2 origin, size;

    /** Bottom right corner. */
    [[nodiscard]] ImVec2 end() const
    {
        const auto &[left, top] = origin;
        const auto &[width, height] = size;
        return {left + width, top + height};
    }

    /** Test a pixel, including the border. A NaN coordinate is always outside. */
    [[nodiscard]] bool contains(ImVec2 point) const
    {
        const auto &[left, top] = origin;
        const auto [right, bottom] = end();
        const auto &[x, y] = point;
        return x >= left && y >= top && x <= right && y <= bottom;
    }
};

/** Place a box at the start, middle or end of a padded span, for slots 0, 1 and 2. */
[[nodiscard]] constexpr float anchored(float origin, float space, float length, float pad, int slot) noexcept
{
    return origin + pad + (space - length - 2 * pad) * slot / 2;
}

/** Place a box of a known size at an edge, a corner or the center of a rectangle. */
[[nodiscard]] constexpr viewport corner_box(viewport rect, ImVec2 size, float pad, position corner) noexcept
{
    const auto &[origin, space] = rect;
    const auto slot = std::to_underlying(corner);
    return {{anchored(origin.x, space.x, size.x, pad, slot % 3), anchored(origin.y, space.y, size.y, pad, slot / 3)},
            size};
}

/** Index of the newest visible sample. A zero count means the figure is not animated. */
[[nodiscard]] constexpr std::size_t latest_sample(std::size_t count, std::size_t size) noexcept
{
    return (count ? count : size) - 1;
}

/** Bounds at the same distance on both sides of a value. */
[[nodiscard]] constexpr limits around(double center, double radius) noexcept
{
    return {center - radius, center + radius};
}

/** Squared pixel distance. It orders candidates like the distance without a square root. */
[[nodiscard]] inline double squared_distance(ImVec2 a, ImVec2 b) noexcept
{
    const auto &[ax, ay] = a;
    const auto &[bx, by] = b;
    const double dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}

/** Bring an angle back within one turn once it completes one. Smaller angles are unchanged. */
[[nodiscard]] inline double wrap_turn(double degrees)
{
    return std::abs(degrees) >= full_turn ? std::remainder(degrees, double{full_turn}) : degrees;
}

/** Convert an angle of any size to radians within half a turn of zero. */
[[nodiscard]] inline float radians(float degrees)
{
    return std::remainder(degrees, float{full_turn}) * std::numbers::pi_v<float> / (full_turn / 2);
}

/** The two rear corners of an arrowhead. `back` leads from its tip to the middle of its base. */
[[nodiscard]] inline std::array<ImVec2, 2> head_corners(ImVec2 tip, ImVec2 back)
{
    const auto &[x, y] = tip;
    const auto &[u, v] = back;
    const auto corner = [&](float side) { return ImVec2{x + u - side * v, y + v + side * u}; };
    return {corner(head_half_width), corner(-head_half_width)};
}

/** Rotate a point about a center. Positive angles are counterclockwise as seen on the screen. */
[[nodiscard]] inline ImVec2 rotate(ImVec2 point, ImVec2 center, float cosine, float sine)
{
    const auto &[px, py] = point;
    const auto &[cx, cy] = center;
    return {cx + cosine * (px - cx) + sine * (py - cy), cy - sine * (px - cx) + cosine * (py - cy)};
}

/** Point at an angle on a circle. The angle is in radians and grows clockwise on the screen. */
[[nodiscard]] inline ImVec2 on_circle(ImVec2 center, float radius, float angle)
{
    const auto &[x, y] = center;
    return {x + radius * std::cos(angle), y + radius * std::sin(angle)};
}
} // namespace plots::detail
