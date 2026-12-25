/** @file */
#pragma once

#include "concepts.h"

#include "numerical.h"
#include "vec2.h"
#include "vec3.h"

#include <cmath>
#include <stdexcept>

namespace math::vec 
{
    namespace detail
    {
        template<Real real>
        constexpr void check_normalization_length(real length)
        {
            if (math::numeric::zero(length))
                throw std::domain_error("Cannot normalize a zero vector");
        }
    }

    /** Dot product, a · b = ax bx + ay by. */
    template<math::Real real>
    constexpr real dot(real ax, real ay, real bx, real by)
    {
        real x_prod { ax * bx };
        real y_prod { ay * by };
        return x_prod + y_prod;
    }

    /** Dot product, a · b = ax bx + ay by + az bz. */
    template<math::Real real>
    constexpr real dot(real ax, real ay, real az, real bx, real by, real bz)
    {
        real x_prod { ax * bx };
        real y_prod { ay * by };
        real z_prod { az * bz };
        return x_prod + y_prod + z_prod;
    }

    /** Signed z-component of a × b, ax by − ay bx. */
    template<math::Real real>
    constexpr real cross(real ax, real ay, real bx, real by)
    {
        real z_comp { (ax * by) - (ay * bx) };
        return z_comp;
    }

    /** Right-handed cross product, (ay bz − az by, az bx − ax bz, ax by − ay bx). */
    template<math::Real real>
    constexpr Vec3<real> cross(real ax, real ay, real az, real bx, real by, real bz)
    {
        real x_comp { (ay * bz) - (az * by) };
        real y_comp { (az * bx) - (ax * bz) };
        real z_comp { (ax * by) - (ay * bx) };

        return {x_comp, y_comp, z_comp};
    }

    /** Squared length, x² + y². */
    template<math::Real real>
    constexpr real squared_magnitude(real x, real y)
    {
        return dot(x, y, x, y);
    }

    /** Squared length, x² + y² + z². */
    template<math::Real real>
    constexpr real squared_magnitude(real x, real y, real z)
    {
        return dot(x, y, z, x, y, z);
    }

    /** Euclidean length, √(x² + y²). */
    template<math::Real real>
    constexpr real magnitude(real x, real y)
    {
        return std::hypot(x, y);
    }

    /** Euclidean length, √(x² + y² + z²). */
    template<math::Real real>
    constexpr real magnitude(real x, real y, real z)
    {
        return std::hypot(x, y, z);
    }

    /** Unit direction v / |v|. A zero vector has no direction. */
    template<math::Real real>
    constexpr Vec2<real> normalize(real x, real y)
    {
        real length { magnitude(x, y) };
        detail::check_normalization_length(length);

        return {x / length, y / length};
    }

    /** Unit direction v / |v|. A zero vector has no direction. */
    template<math::Real real>
    constexpr Vec3<real> normalize(real x, real y, real z)
    {
        real length { magnitude(x, y, z) };
        detail::check_normalization_length(length);

        return {x / length, y / length, z / length};
    }

    /** Planar distance |b − a|. */
    template<math::Real real>
    constexpr real distance(real ax, real ay, real bx, real by)
    {
        real dx { bx - ax };
        real dy { by - ay };
        return magnitude(dx, dy);
    }

    /** Spatial distance |b − a|. */
    template<math::Real real>
    constexpr real distance(real ax, real ay, real az, real bx, real by, real bz)
    {
        real dx { bx - ax };
        real dy { by - ay };
        real dz { bz - az };
        return magnitude(dx, dy, dz);
    }

    /** Projection onto nonzero b, (a · b̂)b̂. */
    template<math::Real real>
    constexpr Vec2<real> project(real ax, real ay, real bx, real by)
    {
        const auto [dx, dy] = normalize(bx, by);
        real scale { dot(ax, ay, dx, dy) };

        return {scale * dx, scale * dy};
    }

    /** Projection onto nonzero b, (a · b̂)b̂. */
    template<math::Real real>
    constexpr Vec3<real> project(real ax, real ay, real az, real bx, real by, real bz)
    {
        const auto [dx, dy, dz] = normalize(bx, by, bz);
        real scale { dot(ax, ay, az, dx, dy, dz) };

        return {scale * dx, scale * dy, scale * dz};
    }

    /** Rotate counterclockwise by θ radians to (x cos θ − y sin θ, x sin θ + y cos θ). */
    template<math::Real real>
    constexpr Vec2<real> rotate(real x, real y, real angle)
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
    template<math::Real real>
    constexpr  Vec3<real> rotate(real x, real y, real z, real kx, real ky, real kz, real angle)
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
    template<math::Real real>
    constexpr real dot(const Vec2<real>& a, const Vec2<real>& b)
    {
        return dot(a.x, a.y, b.x, b.y);
    }

    /** Spatial dot product. */
    template<math::Real real>
    constexpr real dot(const Vec3<real>& a, const Vec3<real>& b)
    {
        return dot(a.x, a.y, a.z, b.x, b.y, b.z);
    }

    /** Signed area of the parallelogram spanned by a and b. */
    template<math::Real real>
    constexpr real cross(const Vec2<real>& a, const Vec2<real>& b)
    {
        return cross(a.x, a.y, b.x, b.y);
    }

    /** Right-handed normal with magnitude equal to the parallelogram area. */
    template<math::Real real>
    constexpr Vec3<real> cross(const Vec3<real>& a, const Vec3<real>& b)
    {
        return cross(a.x, a.y, a.z, b.x, b.y, b.z);
    }

    /** Planar squared length. */
    template<math::Real real>
    constexpr real squared_magnitude(const Vec2<real>& v)
    {
        return squared_magnitude(v.x, v.y);
    }

    /** Spatial squared length. */
    template<math::Real real>
    constexpr real squared_magnitude(const Vec3<real>& v)
    {
        return squared_magnitude(v.x, v.y, v.z);
    }

    /** Planar Euclidean length. */
    template<math::Real real>
    constexpr real magnitude(const Vec2<real>& v)
    {
        return magnitude(v.x, v.y);
    }

    /** Spatial Euclidean length. */
    template<math::Real real>
    constexpr real magnitude(const Vec3<real>& v)
    {
        return magnitude(v.x, v.y, v.z);
    }

    /** Unit direction of a nonzero planar vector. */
    template<math::Real real>
    constexpr Vec2<real> normalize(const Vec2<real>& v)
    {
        return normalize(v.x, v.y);
    }

    /** Unit direction of a nonzero spatial vector. */
    template<math::Real real>
    constexpr Vec3<real> normalize(const Vec3<real>& v)
    {
        return normalize(v.x, v.y, v.z);
    }

    /** Euclidean distance in the plane. */
    template<math::Real real>
    constexpr real distance(const Vec2<real>& a, const Vec2<real>& b)
    {
        return distance(a.x, a.y, b.x, b.y);
    }

    /** Euclidean distance in space. */
    template<math::Real real>
    constexpr real distance(const Vec3<real>& a, const Vec3<real>& b)
    {
        return distance(a.x, a.y, a.z, b.x, b.y, b.z);
    }

    /** Project a onto the direction of nonzero b. */
    template<math::Real real>
    constexpr Vec2<real> project(const Vec2<real>& a, const Vec2<real>& b)
    {
        return project(a.x, a.y, b.x, b.y);
    }

    /** Project a onto the direction of nonzero b. */
    template<math::Real real>
    constexpr Vec3<real> project(const Vec3<real>& a, const Vec3<real>& b)
    {
        return project(a.x, a.y, a.z, b.x, b.y, b.z);
    }

    /** Positive angles turn counterclockwise in radians. */
    template<math::Real real>
    constexpr Vec2<real> rotate(const Vec2<real>& v, real angle)
    {
        return rotate(v.x, v.y, angle);
    }

    /** Rotate about a nonzero axis by the given angle in radians. */
    template<math::Real real>
    constexpr Vec3<real> rotate(const Vec3<real>& v, const Vec3<real>& axis, real angle)
    {
        return rotate(v.x, v.y, v.z, axis.x, axis.y, axis.z, angle);
    }
}
