/**
 * @file kepler.h
 * @brief Universal-variable two-body propagation for a Kepler drift.
 */
#pragma once

#include "physical_validation.h"

#include "concepts.h"
#include "numerical.h"
#include "vec.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace math::orbit
{
    namespace detail
    {
        /** @brief Universal functions U1, U2 and U3 for a dimensionless anomaly. */
        template<Real real>
        struct UniversalFunctions
        {
            real u1; ///< \f$x-\alpha U_3\f$, used in the velocity update.
            real u2; ///< \f$x^2 C(\alpha x^2)\f$, the scaled second Stumpff function.
            real u3; ///< \f$x^3 S(\alpha x^2)\f$, the scaled third Stumpff function.
        };

        /** @brief Signed time error in the dimensionless Kepler equation. */
        template<Real real>
        [[nodiscard]] constexpr real residual(const UniversalFunctions<real>& functions,
                                              real sigma, real tau)
        {
            const auto& [u1, u2, u3] = functions;
            return u1 + sigma * u2 + u3 - tau;
        }

        template<Real real>
        constexpr bool series_term(real z, int k, real& c, real& s, real& dc, real& ds)
        {
            dc *= -z / (k * (k - 1));
            ds *= -z / (k * (k + 1));
            c += dc;
            s += ds;
            return std::abs(dc) <= std::numeric_limits<real>::epsilon() * c;
        }

        template<Real real>
        constexpr UniversalFunctions<real> stumpff_series(real x, real z)
        {
            real c = real{1} / 2;
            real s = real{1} / 6;
            real dc = c;
            real ds = s;
            for (int k = 4; k <= 32; k += 2)
            {
                if (series_term(z, k, c, s, dc, ds))
                    break;
            }
            return {x * (1 - z * s), x * x * c, x * x * x * s};
        }

        template<math::Real real>
        constexpr UniversalFunctions<real> conic_functions(real x, real alpha)
        {
            const real root = std::sqrt(std::abs(alpha));
            const real angle = root * x;
            const bool bound = alpha > 0;
            const real u1 = (bound ? std::sin(angle) : std::sinh(angle)) / root;
            const real half = (bound ? std::sin(angle / 2) : std::sinh(angle / 2)) / root;
            return {u1, 2 * half * half, (x - u1) / alpha};
        }

        /** @brief Evaluate the universal functions at anomaly x and inverse semimajor axis alpha. */
        template<Real real>
        constexpr UniversalFunctions<real> universal_functions(real x, real alpha)
        {
            const real z = alpha * x * x;
            // Series avoid cancellation near the parabolic limit and for short steps.
            if (std::abs(z) < real{0.5})
                return stumpff_series(x, z);

            return conic_functions(x, alpha);
        }

        template<Real real>
        constexpr std::pair<real, real> bracket_anomaly(real tau, real alpha, real sigma)
        {
            real lo = 0;
            real hi = std::min(tau, real{1} / std::sqrt(std::max(real{1}, std::abs(alpha))));
            while (residual(universal_functions(hi, alpha), sigma, tau) < 0)
            {
                lo = hi;
                hi *= 2;
                if (!numeric::finite(hi))
                {
                    throw std::range_error("Cannot bracket the Kepler anomaly");
                }
            }
            return {lo, hi};
        }

        template<Real real>
        constexpr real refine_anomaly(real x, real error, real radius, real& lo, real& hi)
        {
            if (error < 0)
                lo = x;
            else
                hi = x;

            const real next = numeric::positive_finite(radius) ? x - error / radius : lo;
            const bool inside = next > lo && next < hi;
            return inside ? next : lo + (hi - lo) / 2;
        }

        template<Real real>
        constexpr bool converged(real error, real tau)
        {
            constexpr real tolerance = 8 * std::numeric_limits<real>::epsilon();
            return std::abs(error) <= tolerance * tau;
        }

        template<math::Real real>
        constexpr bool kepler_iteration(real tau, real alpha, real sigma, real& x,
                                        real& lo, real& hi, UniversalFunctions<real>& u)
        {
            u = universal_functions(x, alpha);
            const real error = residual(u, sigma, tau);
            if (converged(error, tau))
                return true;
            const real radius = 1 + sigma * u.u1 + (1 - alpha) * u.u2;
            x = refine_anomaly(x, error, radius, lo, hi);
            return false;
        }

        /**
         * @brief Solve \f$U_1+\sigma U_2+U_3=\tau\f$ for positive elapsed time.
         * Newton's derivative is the orbital radius in initial-radius units.
         * Bisect when a Newton iteration leaves the root bracket.
         */
        template<Real real>
        constexpr UniversalFunctions<real> solve_kepler(real tau, real alpha, real sigma)
        {
            auto [lo, hi] = bracket_anomaly(tau, alpha, sigma);
            real x = hi;
            UniversalFunctions<real> u{};
            for (int iteration = 0; iteration < 128; ++iteration)
                if (kepler_iteration(tau, alpha, sigma, x, lo, hi, u))
                    return u;
            throw std::runtime_error("Kepler iteration did not converge");
        }

        template<Real real>
        constexpr real initial_radius(const Vec3<real>& position, const Vec3<real>& velocity, real mu, real dt)
        {
            const real r0 = vec::magnitude(position);
            const bool valid = physical::valid_orbital_parameters(r0, mu)
                            && numeric::finite(velocity) && numeric::finite(dt);
            if (!valid)
            {
                throw std::invalid_argument("Invalid Kepler drift inputs");
            }
            return r0;
        }

        template<Real real>
        constexpr real reduced_time(real tau, real alpha)
        {
            const bool representable = numeric::finite(alpha) && numeric::finite(tau) && tau != 0;
            if (!representable)
            {
                throw std::range_error("Kepler drift scale out of range");
            }
            if (alpha > 0)
            {
                const real period = 2 * std::numbers::pi_v<real> / (alpha * std::sqrt(alpha));
                tau = std::remainder(tau, period);
            }
            return tau;
        }

        template<Real real>
        constexpr Vec3<real> scaled_sum(const Vec3<real>& r, const Vec3<real>& v, real f, real g)
        {
            const auto& [rx, ry, rz] = r;
            const auto& [vx, vy, vz] = v;
            return {f*rx + g*vx, f*ry + g*vy, f*rz + g*vz};
        }

        template<Real real>
        constexpr Vec3<real> divide(const Vec3<real>& value, real scale)
        {
            const auto& [x, y, z] = value;
            return {x / scale, y / scale, z / scale};
        }

        template<Real real>
        constexpr Vec3<real> multiply(const Vec3<real>& value, real scale)
        {
            const auto& [x, y, z] = value;
            return {scale * x, scale * y, scale * z};
        }

        template<Real real>
        constexpr std::pair<Vec3<real>, Vec3<real>> restore_units(
            const Vec3<real>& q, const Vec3<real>& w, real r0, real speed)
        {
            const auto pos = multiply(q, r0);
            const auto vel = multiply(w, speed);
            if (!numeric::finite(pos) || !numeric::finite(vel))
            {
                throw std::range_error("Non-finite Kepler drift result");
            }
            return {pos, vel};
        }

        template<Real real>
        constexpr std::pair<Vec3<real>, Vec3<real>> drift_orbit(
            const Vec3<real>& r, const Vec3<real>& v, real alpha, real tau, real r0, real speed)
        {
            const real sign = std::copysign(real{1}, tau);
            const auto [u1, u2, u3] = solve_kepler(std::abs(tau), alpha, sign * vec::dot(r, v));
            const auto q = scaled_sum(r, v, 1 - u2, tau - sign * u3);
            const real radius = vec::magnitude(q);
            if (!numeric::positive_finite(radius))
            {
                throw std::range_error("Singular Kepler drift");
            }
            const auto w = scaled_sum(r, v, -sign * u1 / radius, 1 - u2 / radius);
            return restore_units(q, w, r0, speed);
        }

        template<math::Real real>
        constexpr std::pair<Vec3<real>, Vec3<real>> propagate_scaled(
            const Vec3<real>& position, const Vec3<real>& velocity, real r0, real speed, real dt)
        {
            const auto r = divide(position, r0);
            const auto v = divide(velocity, speed);
            const real alpha = 2 - vec::dot(v, v);
            const real tau = reduced_time(dt * (speed / r0), alpha);
            if (tau == 0)
                return {position, velocity};
            return drift_orbit(r, v, alpha, tau, r0, speed);
        }
    }

    /**
     * @brief Propagate one non-colliding relative orbit by signed time dt.
     * @param position Relative position at the start of the drift.
     * @param velocity Relative velocity at the start of the drift.
     * @param mu Positive gravitational parameter in consistent units.
     * @param dt Signed elapsed time, including zero for an identity step.
     * @return Final relative position and velocity, in the input units.
     * @details Solve the universal Kepler equation in units of initial radius
     * and circular speed. The Lagrange coefficients propagate
     * \f$\ddot{\mathbf r}=-\mu\mathbf r/|\mathbf r|^3\f$.
     * @throws std::invalid_argument If the inputs are non-finite or radius or mu is nonpositive.
     * @throws std::runtime_error If the solve fails or its result cannot be represented.
     */
    template<Real real>
    [[nodiscard]] constexpr std::pair<Vec3<real>, Vec3<real>> propagate_kepler(
        const Vec3<real>& position, const Vec3<real>& velocity, real mu, real dt)
    {
        const real r0 = detail::initial_radius(position, velocity, mu, dt);
        if (dt == 0)
            return {position, velocity};
        const real speed = std::sqrt(mu / r0);
        return detail::propagate_scaled(position, velocity, r0, speed, dt);
    }
}
