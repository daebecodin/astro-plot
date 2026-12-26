/** @file */
#pragma once

#include "concepts.h"

#include "numerical.h"
#include "vec2.h"
#include "vec3.h"

#include <cmath>
#include <stdexcept>

namespace astro::math::vec
{
    namespace detail
    {
        template<floating_point real>
        constexpr void check_normalization_length(real length)
        {
            if (numeric::zero(length))
                throw std::domain_error("Cannot normalize a zero vector");
        }
    }

    /** Dot product, a · b = ax bx + ay by. */
    template<math::floating_point real>
    constexpr real dot(real ax, real ay, real bx, real by)
    {
        real x_prod { ax * bx };
        real y_prod { ay * by };
        return x_prod + y_prod;
    }

    /** Dot product, a · b = ax bx + ay by + az bz. */
    template<math::floating_point real>
    constexpr real dot(real ax, real ay, real az, real bx, real by, real bz)
    {
        real x_prod { ax * bx };
        real y_prod { ay * by };
        real z_prod { az * bz };
        return x_prod + y_prod + z_prod;
    }

    /** Signed z-component of a × b, ax by − ay bx. */
    template<math::floating_point real>
    constexpr real cross(real ax, real ay, real bx, real by)
    {
        real z_comp { (ax * by) - (ay * bx) };
        return z_comp;
    }

    /** Right-handed cross product, (ay bz − az by, az bx − ax bz, ax by − ay bx). */
    template<math::floating_point real>
    constexpr vec3<real> cross(real ax, real ay, real az, real bx, real by, real bz)
    {
        real x_comp { (ay * bz) - (az * by) };
        real y_comp { (az * bx) - (ax * bz) };
        real z_comp { (ax * by) - (ay * bx) };

        return {x_comp, y_comp, z_comp};
    }

    /** Squared length, x² + y². */
    template<math::floating_point real>
    constexpr real squared_magnitude(real x, real y)
    {
        return dot(x, y, x, y);
    }

    /** Squared length, x² + y² + z². */
    template<math::floating_point real>
    constexpr real squared_magnitude(real x, real y, real z)
    {
        return dot(x, y, z, x, y, z);
    }

    /** Euclidean length, √(x² + y²). */
    template<math::floating_point real>
    constexpr real magnitude(real x, real y)
    {
        return std::hypot(x, y);
    }

    /** Euclidean length, √(x² + y² + z²). */
    template<math::floating_point real>
    constexpr real magnitude(real x, real y, real z)
    {
        return std::hypot(x, y, z);
    }

    /** Unit direction v / |v|. A zero vector has no direction. */
    template<math::floating_point real>
    constexpr vec2<real> normalize(real x, real y)
    {
        real length { magnitude(x, y) };
        detail::check_normalization_length(length);

        return {x / length, y / length};
    }

    /** Unit direction v / |v|. A zero vector has no direction. */
    template<math::floating_point real>
    constexpr vec3<real> normalize(real x, real y, real z)
    {
        real length { magnitude(x, y, z) };
        detail::check_normalization_length(length);

        return {x / length, y / length, z / length};
    }

    /** Planar distance |b − a|. */
    template<math::floating_point real>
    constexpr real distance(real ax, real ay, real bx, real by)
    {
        real dx { bx - ax };
        real dy { by - ay };
        return magnitude(dx, dy);
    }

    /** Spatial distance |b − a|. */
    template<math::floating_point real>
    constexpr real distance(real ax, real ay, real az, real bx, real by, real bz)
    {
        real dx { bx - ax };
        real dy { by - ay };
        real dz { bz - az };
        return magnitude(dx, dy, dz);
    }

    /** Projection onto nonzero b, (a · b̂)b̂. */
    template<math::floating_point real>
    constexpr vec2<real> project(real ax, real ay, real bx, real by)
    {
        const auto [dx, dy] = normalize(bx, by);
        real scale { dot(ax, ay, dx, dy) };

        return {scale * dx, scale * dy};
    }

    /** Projection onto nonzero b, (a · b̂)b̂. */
    template<math::floating_point real>
    constexpr vec3<real> project(real ax, real ay, real az, real bx, real by, real bz)
    {
        const auto [dx, dy, dz] = normalize(bx, by, bz);
        real scale { dot(ax, ay, az, dx, dy, dz) };

        return {scale * dx, scale * dy, scale * dz};
    }

    /** Rotate counterclockwise by θ radians to (x cos θ − y sin θ, x sin θ + y cos θ). */
    template<math::floating_point real>
    constexpr vec2<real> rotate(real x, real y, real angle)
    {
        real cos_angle { std::cos(angle) };
        real sin_angle { std::sin(angle) };
        real x_comp { x * cos_angle - y * sin_angle };
        real y_comp { x * sin_angle + y * cos_angle };

        return {x_comp, y_comp};
    }

    /**
     * Rodrigues rotation about a nonzero axis with unit direction k, in radians.
     * v′ = v cos θ + (k × v) sin θ + k(k · v)(1 − cos θ).
     */
    template<math::floating_point real>
    constexpr  vec3<real> rotate(real x, real y, real z, real kx, real ky, real kz, real angle)
    {
        const auto [ux, uy, uz] = normalize(kx, ky, kz);
        real cos_angle { std::cos(angle) };
        real sin_angle { std::sin(angle) };
        const auto [cx, cy, cz] = cross(ux, uy, uz, x, y, z);
        const real scale = dot(ux, uy, uz, x, y, z) * (real{1} - cos_angle);
        return {x * cos_angle + cx * sin_angle + ux * scale,
                y * cos_angle + cy * sin_angle + uy * scale,
                z * cos_angle + cz * sin_angle + uz * scale};
    }

    /** Planar dot product. */
    template<math::floating_point real>
    constexpr real dot(const vec2<real>& a, const vec2<real>& b)
    {
        const auto& [ax, ay] = a;
        const auto& [bx, by] = b;
        return dot(ax, ay, bx, by);
    }

    /** Spatial dot product. */
    template<math::floating_point real>
    constexpr real dot(const vec3<real>& a, const vec3<real>& b)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return dot(ax, ay, az, bx, by, bz);
    }

    /** Signed area of the parallelogram spanned by a and b. */
    template<math::floating_point real>
    constexpr real cross(const vec2<real>& a, const vec2<real>& b)
    {
        const auto& [ax, ay] = a;
        const auto& [bx, by] = b;
        return cross(ax, ay, bx, by);
    }

    /** Right-handed normal with magnitude equal to the parallelogram area. */
    template<math::floating_point real>
    constexpr vec3<real> cross(const vec3<real>& a, const vec3<real>& b)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return cross(ax, ay, az, bx, by, bz);
    }

    /** Planar squared length. */
    template<math::floating_point real>
    constexpr real squared_magnitude(const vec2<real>& v)
    {
        const auto& [x, y] = v;
        return squared_magnitude(x, y);
    }

    /** Spatial squared length. */
    template<math::floating_point real>
    constexpr real squared_magnitude(const vec3<real>& v)
    {
        const auto& [x, y, z] = v;
        return squared_magnitude(x, y, z);
    }

    /** Planar Euclidean length. */
    template<math::floating_point real>
    constexpr real magnitude(const vec2<real>& v)
    {
        const auto& [x, y] = v;
        return magnitude(x, y);
    }

    /** Spatial Euclidean length. */
    template<math::floating_point real>
    constexpr real magnitude(const vec3<real>& v)
    {
        const auto& [x, y, z] = v;
        return magnitude(x, y, z);
    }

    /** Unit direction of a nonzero planar vector. */
    template<math::floating_point real>
    constexpr vec2<real> normalize(const vec2<real>& v)
    {
        const auto& [x, y] = v;
        return normalize(x, y);
    }

    /** Unit direction of a nonzero spatial vector. */
    template<math::floating_point real>
    constexpr vec3<real> normalize(const vec3<real>& v)
    {
        const auto& [x, y, z] = v;
        return normalize(x, y, z);
    }

    /** Euclidean distance in the plane. */
    template<math::floating_point real>
    constexpr real distance(const vec2<real>& a, const vec2<real>& b)
    {
        const auto& [ax, ay] = a;
        const auto& [bx, by] = b;
        return distance(ax, ay, bx, by);
    }

    /** Euclidean distance in space. */
    template<math::floating_point real>
    constexpr real distance(const vec3<real>& a, const vec3<real>& b)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return distance(ax, ay, az, bx, by, bz);
    }

    /** Project a onto the direction of nonzero b. */
    template<math::floating_point real>
    constexpr vec2<real> project(const vec2<real>& a, const vec2<real>& b)
    {
        const auto& [ax, ay] = a;
        const auto& [bx, by] = b;
        return project(ax, ay, bx, by);
    }

    /** Project a onto the direction of nonzero b. */
    template<math::floating_point real>
    constexpr vec3<real> project(const vec3<real>& a, const vec3<real>& b)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return project(ax, ay, az, bx, by, bz);
    }

    /** Positive angles turn counterclockwise in radians. */
    template<math::floating_point real>
    constexpr vec2<real> rotate(const vec2<real>& v, real angle)
    {
        const auto& [x, y] = v;
        return rotate(x, y, angle);
    }

    /** Rotate about a nonzero axis by the given angle in radians. */
    template<math::floating_point real>
    constexpr vec3<real> rotate(const vec3<real>& v, const vec3<real>& axis, real angle)
    {
        const auto& [x, y, z] = v;
        const auto& [kx, ky, kz] = axis;
        return rotate(x, y, z, kx, ky, kz, angle);
    }
}
