/**
 * @file vec.h
 * @brief Two-dimensional and three-dimensional vector algebra.
 * Vector algebra uses floating-point component types constrained by math::Real.
 */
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


    /**
     * @brief Compute the dot product of two 2D vectors.
     * @param ax,ay Components of vector a.
     * @param bx,by Components of vector b.
     * @return Scalar dot product.
     * \f[ \mathbf{a} \cdot \mathbf{b} = a_x b_x + a_y b_y \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real dot(real ax, real ay, real bx, real by)
        {
            real x_prod { ax * bx };
            real y_prod { ay * by };
            return x_prod + y_prod;
        }

    /**
     * @brief Compute the dot product of two 3D vectors.
     * @param ax,ay,az Components of vector a.
     * @param bx,by,bz Components of vector b.
     * @return Scalar dot product.
     * \f[ \mathbf{a} \cdot \mathbf{b} = a_x b_x + a_y b_y + a_z b_z \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real dot(real ax, real ay, real az, real bx, real by, real bz)
        {
            real x_prod { ax * bx };
            real y_prod { ay * by };
            real z_prod { az * bz };
            return x_prod + y_prod + z_prod;
        }

    /**
     * @brief Compute the signed z-component of the 2D cross product.
     * @param ax,ay Components of vector a.
     * @param bx,by Components of vector b.
     * @return Scalar z-component.
     * \f[ (\mathbf{a} \times \mathbf{b})_z = a_x b_y - a_y b_x \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real cross(real ax, real ay, real bx, real by)
        {
            real z_comp { (ax * by) - (ay * bx) };
            return z_comp;
        }

    /**
     * @brief Compute the cross product of two 3D vectors.
     * @param ax,ay,az Components of vector a.
     * @param bx,by,bz Components of vector b.
     * @return Vector perpendicular to a and b.
     * \f[
     * \mathbf{a} \times \mathbf{b} =
     * \begin{pmatrix}
     * a_y b_z - a_z b_y \\
     * a_z b_x - a_x b_z \\
     * a_x b_y - a_y b_x
     * \end{pmatrix}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> cross(real ax, real ay, real az, real bx, real by, real bz)
        {
            real x_comp { (ay * bz) - (az * by) };
            real y_comp { (az * bx) - (ax * bz) };
            real z_comp { (ax * by) - (ay * bx) };

            return {x_comp, y_comp, z_comp};
        }

    /**
     * @brief Compute the squared magnitude of a 2D vector.
     * @param x,y Vector components.
     * @return Squared vector length.
     * \f[ \|\mathbf{v}\|^2 = x^2 + y^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real squared_magnitude(real x, real y)
        {
            return dot(x, y, x, y);
        }

    /**
     * @brief Compute the squared magnitude of a 3D vector.
     * @param x,y,z Vector components.
     * @return Squared vector length.
     * \f[ \|\mathbf{v}\|^2 = x^2 + y^2 + z^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real squared_magnitude(real x, real y, real z)
        {
            return dot(x, y, z, x, y, z);
        }

    /**
     * @brief Compute the magnitude of a 2D vector.
     * @param x,y Vector components.
     * @return Vector length.
     * \f[ \|\mathbf{v}\| = \sqrt{x^2 + y^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real magnitude(real x, real y)
        {
            return std::hypot(x, y);
        }

    /**
     * @brief Compute the magnitude of a 3D vector.
     * @param x,y,z Vector components.
     * @return Vector length.
     * \f[ \|\mathbf{v}\| = \sqrt{x^2 + y^2 + z^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real magnitude(real x, real y, real z)
        {
            return std::hypot(x, y, z);
        }

    /**
     * @brief Normalize a 2D vector.
     * @param x,y Vector components.
     * @return Unit vector in the original direction.
     * @throws std::domain_error If the vector has zero magnitude.
     * \f[ \hat{\mathbf{v}} = \frac{\mathbf{v}}{\|\mathbf{v}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> normalize(real x, real y)
        {
            real length { magnitude(x, y) };
            detail::check_normalization_length(length);

            return {x / length, y / length};
        }

    /**
     * @brief Normalize a 3D vector.
     * @param x,y,z Vector components.
     * @return Unit vector in the original direction.
     * @throws std::domain_error If the vector has zero magnitude.
     * \f[ \hat{\mathbf{v}} = \frac{\mathbf{v}}{\|\mathbf{v}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> normalize(real x, real y, real z)
        {
            real length { magnitude(x, y, z) };
            detail::check_normalization_length(length);

            return {x / length, y / length, z / length};
        }

    /**
     * @brief Compute the Euclidean distance between two 2D points.
     * @param ax,ay Coordinates of point a.
     * @param bx,by Coordinates of point b.
     * @return Distance between the points.
     * \f[ d(\mathbf{a},\mathbf{b}) = \sqrt{(b_x-a_x)^2+(b_y-a_y)^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real distance(real ax, real ay, real bx, real by)
        {
            real dx { bx - ax };
            real dy { by - ay };
            return magnitude(dx, dy);
        }

    /**
     * @brief Compute the Euclidean distance between two 3D points.
     * @param ax,ay,az Coordinates of point a.
     * @param bx,by,bz Coordinates of point b.
     * @return Distance between the points.
     * \f[ d(\mathbf{a},\mathbf{b}) = \sqrt{(b_x-a_x)^2+(b_y-a_y)^2+(b_z-a_z)^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real distance(real ax, real ay, real az, real bx, real by, real bz)
        {
            real dx { bx - ax };
            real dy { by - ay };
            real dz { bz - az };
            return magnitude(dx, dy, dz);
        }

    /**
     * @brief Project a 2D vector a onto vector b.
     * @param ax,ay Components of vector a.
     * @param bx,by Components of vector b.
     * @return Vector projection along b.
     * @throws std::domain_error If b has zero magnitude.
     * \f[
     * \operatorname{proj}_{\mathbf{b}}\mathbf{a} =
     * \frac{\mathbf{a}\cdot\mathbf{b}}{\mathbf{b}\cdot\mathbf{b}}\mathbf{b}
     * = (\mathbf{a}\cdot\hat{\mathbf{b}})\hat{\mathbf{b}}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> project(real ax, real ay, real bx, real by)
        {
            const auto [dx, dy] = normalize(bx, by);
            real scale { dot(ax, ay, dx, dy) };

            return {scale * dx, scale * dy};
        }

    /**
     * @brief Project a 3D vector a onto vector b.
     * @param ax,ay,az Components of vector a.
     * @param bx,by,bz Components of vector b.
     * @return Vector projection along b.
     * @throws std::domain_error If b has zero magnitude.
     * \f[
     * \operatorname{proj}_{\mathbf{b}}\mathbf{a} =
     * \frac{\mathbf{a}\cdot\mathbf{b}}{\mathbf{b}\cdot\mathbf{b}}\mathbf{b}
     * = (\mathbf{a}\cdot\hat{\mathbf{b}})\hat{\mathbf{b}}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> project(real ax, real ay, real az, real bx, real by, real bz)
        {
            const auto [dx, dy, dz] = normalize(bx, by, bz);
            real scale { dot(ax, ay, az, dx, dy, dz) };

            return {scale * dx, scale * dy, scale * dz};
        }

    /**
     * @brief Rotate a 2D vector about the origin (positive angles counterclockwise).
     * @param x,y Vector components.
     * @param angle Rotation angle in radians.
     * @return Rotated vector.
     * \f[
     * \begin{pmatrix} x' \\ y' \end{pmatrix} =
     * \begin{pmatrix}
     * x\cos\theta - y\sin\theta \\
     * x\sin\theta + y\cos\theta
     * \end{pmatrix}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> rotate(real x, real y, real angle)
        {
            real cos_angle { std::cos(angle) };
            real sin_angle { std::sin(angle) };
            real x_comp { x * cos_angle - y * sin_angle };
            real y_comp { x * sin_angle + y * cos_angle };

            return {x_comp, y_comp};
        }

    /**
     * @brief Rotate a 3D vector about an arbitrary axis using Rodrigues' formula.
     * @param x,y,z Vector components.
     * @param kx,ky,kz Rotation axis components (normalized internally).
     * @param angle Rotation angle in radians, following the right-hand rule.
     * @return Rotated vector.
     * @throws std::domain_error If the axis has zero magnitude.
     * \f[
     * \mathbf{v}' = \mathbf{v}\cos\theta
     * + (\hat{\mathbf{k}}\times\mathbf{v})\sin\theta
     * + \hat{\mathbf{k}}(\hat{\mathbf{k}}\cdot\mathbf{v})(1-\cos\theta)
     * \f]
     */
    template<typename real>
        requires math::Real<real>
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

    /** @brief Compute the dot product of two 2D vectors.
     * \f[ \mathbf{a}\cdot\mathbf{b}=a_xb_x+a_yb_y \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real dot(const Vec2<real>& a, const Vec2<real>& b)
        {
            const auto& [ax, ay] = a;
            const auto& [bx, by] = b;
            return dot(ax, ay, bx, by);
        }

    /** @brief Compute the dot product of two 3D vectors.
     * \f[ \mathbf{a}\cdot\mathbf{b}=a_xb_x+a_yb_y+a_zb_z \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real dot(const Vec3<real>& a, const Vec3<real>& b)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return dot(ax, ay, az, bx, by, bz);
        }

    /** @brief Compute the signed 2D cross product.
     * \f[ (\mathbf{a}\times\mathbf{b})_z=a_xb_y-a_yb_x \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real cross(const Vec2<real>& a, const Vec2<real>& b)
        {
            const auto& [ax, ay] = a;
            const auto& [bx, by] = b;
            return cross(ax, ay, bx, by);
        }

    /** @brief Compute the cross product of two 3D vectors.
     * \f[ \mathbf{a}\times\mathbf{b}=(a_yb_z-a_zb_y,a_zb_x-a_xb_z,a_xb_y-a_yb_x) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> cross(const Vec3<real>& a, const Vec3<real>& b)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return cross(ax, ay, az, bx, by, bz);
        }

    /** @brief Compute the squared magnitude of a 2D vector.
     * \f[ \|\mathbf{v}\|^2=v_x^2+v_y^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real squared_magnitude(const Vec2<real>& v)
        {
            const auto& [x, y] = v;
            return squared_magnitude(x, y);
        }

    /** @brief Compute the squared magnitude of a 3D vector.
     * \f[ \|\mathbf{v}\|^2=v_x^2+v_y^2+v_z^2 \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real squared_magnitude(const Vec3<real>& v)
        {
            const auto& [x, y, z] = v;
            return squared_magnitude(x, y, z);
        }

    /** @brief Compute the magnitude of a 2D vector.
     * \f[ \|\mathbf{v}\|=\sqrt{v_x^2+v_y^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real magnitude(const Vec2<real>& v)
        {
            const auto& [x, y] = v;
            return magnitude(x, y);
        }

    /** @brief Compute the magnitude of a 3D vector.
     * \f[ \|\mathbf{v}\|=\sqrt{v_x^2+v_y^2+v_z^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real magnitude(const Vec3<real>& v)
        {
            const auto& [x, y, z] = v;
            return magnitude(x, y, z);
        }

    /** @brief Normalize a 2D vector.
     * \f[ \hat{\mathbf{v}}=\frac{\mathbf{v}}{\|\mathbf{v}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> normalize(const Vec2<real>& v)
        {
            const auto& [x, y] = v;
            return normalize(x, y);
        }

    /** @brief Normalize a 3D vector.
     * \f[ \hat{\mathbf{v}}=\frac{\mathbf{v}}{\|\mathbf{v}\|} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> normalize(const Vec3<real>& v)
        {
            const auto& [x, y, z] = v;
            return normalize(x, y, z);
        }

    /** @brief Compute the distance between two 2D points.
     * \f[ d=\|\mathbf{b}-\mathbf{a}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real distance(const Vec2<real>& a, const Vec2<real>& b)
        {
            const auto& [ax, ay] = a;
            const auto& [bx, by] = b;
            return distance(ax, ay, bx, by);
        }

    /** @brief Compute the distance between two 3D points.
     * \f[ d=\|\mathbf{b}-\mathbf{a}\| \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real distance(const Vec3<real>& a, const Vec3<real>& b)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return distance(ax, ay, az, bx, by, bz);
        }

    /** @brief Project a 2D vector a onto vector b.
     * \f[ \operatorname{proj}_{\mathbf{b}}\mathbf{a}=\frac{\mathbf{a}\cdot\mathbf{b}}{\mathbf{b}\cdot\mathbf{b}}\mathbf{b} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> project(const Vec2<real>& a, const Vec2<real>& b)
        {
            const auto& [ax, ay] = a;
            const auto& [bx, by] = b;
            return project(ax, ay, bx, by);
        }

    /** @brief Project a 3D vector a onto vector b.
     * \f[ \operatorname{proj}_{\mathbf{b}}\mathbf{a}=\frac{\mathbf{a}\cdot\mathbf{b}}{\mathbf{b}\cdot\mathbf{b}}\mathbf{b} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> project(const Vec3<real>& a, const Vec3<real>& b)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return project(ax, ay, az, bx, by, bz);
        }

    /** @brief Rotate a 2D vector by an angle in radians.
     * \f[ (x',y')=(x\cos\theta-y\sin\theta,x\sin\theta+y\cos\theta) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> rotate(const Vec2<real>& v, real angle)
        {
            const auto& [x, y] = v;
            return rotate(x, y, angle);
        }

    /** @brief Rotate a 3D vector about an arbitrary axis by an angle in radians.
     * \f[ \mathbf{v}'=\mathbf{v}\cos\theta+(\hat{\mathbf{k}}\times\mathbf{v})\sin\theta+\hat{\mathbf{k}}(\hat{\mathbf{k}}\cdot\mathbf{v})(1-\cos\theta) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> rotate(const Vec3<real>& v, const Vec3<real>& axis, real angle)
        {
            const auto& [x, y, z] = v;
            const auto& [axis_x, axis_y, axis_z] = axis;
            return rotate(x, y, z, axis_x, axis_y, axis_z, angle);
        }
}
