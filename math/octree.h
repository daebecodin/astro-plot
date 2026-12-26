#pragma once

#include "numerical.h"
#include "vec3.h"

#include <cstddef>
#include <stdexcept>

namespace astro::math::octree
{
    /** A cell spans [c - h, c + h] on each axis. */
    template<floating_point real>
    struct cube
    {
        vec3<real> center{};
        real half_width{};
    };

    /** Split planes belong to the positive side. Bits 0, 1 and 2 encode x, y and z. */
    template<floating_point real>
    [[nodiscard]] constexpr std::size_t octant(const vec3<real>& point, const vec3<real>& center)
    {
        const auto& [px, py, pz] = point;
        const auto& [cx, cy, cz] = center;
        using numeric::greater_than_or_equal;
        const std::size_t x = greater_than_or_equal(px, cx);
        const std::size_t y = greater_than_or_equal(py, cy);
        const std::size_t z = greater_than_or_equal(pz, cz);
        return x | (y << 1) | (z << 2);
    }

    /** A child has half-width h/2 and center c + (±h/2, ±h/2, ±h/2). */
    template<floating_point real>
    [[nodiscard]] constexpr cube<real> child(const cube<real>& parent, std::size_t index)
    {
        if (numeric::greater_than_or_equal(index, std::size_t{8}))
            throw std::out_of_range("Invalid octant");

        const auto& [center, half_width] = parent;
        const auto& [x, y, z] = center;
        const real h = half_width / 2;
        const auto offset = [index, h](std::size_t mask)
        {
            return (index & mask) ? h : -h;
        };

        return {{x + offset(0b001), y + offset(0b010), z + offset(0b100)}, h};
    }

    /** Include the outer faces when testing whether a target lies inside the root. */
    template<floating_point real>
    [[nodiscard]] constexpr bool contains(const cube<real>& cell, const vec3<real>& point)
    {
        const auto& [px, py, pz] = point;
        const auto& [center, half_width] = cell;
        const auto& [cx, cy, cz] = center;

        const auto inside = [limit = half_width](real value, real origin)
        {
            return numeric::less_than_or_equal(numeric::absolute_value(value - origin),
                                               limit);
        };
        return inside(px, cx) && inside(py, cy) && inside(pz, cz);
    }
}
