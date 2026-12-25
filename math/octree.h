#pragma once

#include "numerical.h"
#include "vec3.h"

#include <cstddef>
#include <stdexcept>

namespace math::octree
{
    /** A cell spans [c - h, c + h] on each axis. */
    template<Real real>
    struct Cube
    {
        Vec3<real> center{};
        real half_width{};
    };

    /** Split planes belong to the positive side. Bits 0, 1 and 2 encode x, y and z. */
    template<Real real>
    [[nodiscard]] constexpr std::size_t octant(const Vec3<real>& point, const Vec3<real>& center)
    {
        using numeric::greater_than_or_equal;
        const std::size_t x = greater_than_or_equal(point.x, center.x);
        const std::size_t y = greater_than_or_equal(point.y, center.y);
        const std::size_t z = greater_than_or_equal(point.z, center.z);
        return x | (y << 1) | (z << 2);
    }

    /** A child has half-width h/2 and center c + (±h/2, ±h/2, ±h/2). */
    template<Real real>
    [[nodiscard]] constexpr Cube<real> child(const Cube<real>& parent, std::size_t index)
    {
        if (numeric::greater_than_or_equal(index, std::size_t{8}))
            throw std::out_of_range("Invalid octant");

        const real h = parent.half_width / 2;
        const auto& [x, y, z] = parent.center;
        return {{x + ((index & 1) ? h : -h),
                 y + ((index & 2) ? h : -h),
                 z + ((index & 4) ? h : -h)}, h};
    }

    /** Include the outer faces when testing whether a target lies inside the root. */
    template<Real real>
    [[nodiscard]] constexpr bool contains(const Cube<real>& cell, const Vec3<real>& point)
    {
        const auto inside = [&](real value, real center)
        {
            return numeric::less_than_or_equal(numeric::absolute_value(value - center),
                                               cell.half_width);
        };
        return inside(point.x, cell.center.x) && inside(point.y, cell.center.y) &&
               inside(point.z, cell.center.z);
    }
}
