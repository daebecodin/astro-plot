/** @file
 * Find the arrows of a vector field and the shape of their heads in space, for every backend.
 */
#pragma once

#include "plots/primitives/quiver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>

namespace plots::detail
{
/// Visit the arrows of one time step with their entries. An arrow without a position or direction is left out.
void each_arrow(const arrow_field &field, std::size_t step, std::invocable<std::size_t, const arrow_ends &> auto visit)
{
    const auto first = field.first(step);
    for (std::size_t entry = first; entry < first + field.count(); ++entry)
    {
        if (const auto ends = field.at(entry))
        {
            visit(entry, *ends);
        }
    }
}

/** Length of the head as a share of the whole arrow. */
inline constexpr float head_share = .35f;

/** Half the width of an arrowhead, as a share of its length. */
inline constexpr float head_half_width = .45f;

using vector3 = std::array<double, 3>;

/// Move from a point along a direction.
inline vector3 along(const vector3 &point, const vector3 &direction, double amount)
{
    const auto &[x, y, z] = point;
    const auto &[dx, dy, dz] = direction;
    return {x + amount * dx, y + amount * dy, z + amount * dz};
}

/// Return the vector from one point to another.
inline vector3 between(const vector3 &from, const vector3 &to)
{
    return along(to, from, -1);
}

inline vector3 cross(const vector3 &a, const vector3 &b)
{
    const auto &[ax, ay, az] = a;
    const auto &[bx, by, bz] = b;
    return {ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
}

/// Scale a vector to the given length. The vector must not be zero.
inline vector3 with_length(const vector3 &vector, double length)
{
    const auto &[x, y, z] = vector;
    return along({}, vector, length / std::hypot(x, y, z));
}

/// Find a direction at a right angle to a vector.
inline vector3 perpendicular(const vector3 &vector)
{
    /* The axis with the smallest component is never parallel to the vector. */
    const auto size = [](double value) { return std::abs(value); };
    vector3 axis{};
    axis[std::ranges::min_element(vector, {}, size) - vector.begin()] = 1;
    return cross(vector, axis);
}

/// Find the point where the shaft ends and the head begins.
inline vector3 neck(const arrow_ends &ends)
{
    const auto &[tail, tip] = ends;
    return along(tip, between(tip, tail), head_share);
}

/**
 * Return the four corners at the base of the head, in order around the shaft.
 *
 * Together with the tip they form a pyramid, which looks like a triangle from every direction.
 */
inline std::array<vector3, 4> head_base(const arrow_ends &ends)
{
    const auto &[tail, tip] = ends;
    const auto back = between(tip, tail);
    const auto &[x, y, z] = back;
    const double head = head_share * std::hypot(x, y, z), half_width = head * head_half_width;
    const auto base = neck(ends);
    const auto side = with_length(perpendicular(back), half_width);
    const auto other = with_length(cross(back, side), half_width);
    return {along(base, side, 1), along(base, other, 1), along(base, side, -1), along(base, other, -1)};
}
} // namespace plots::detail
