/** @file */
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

namespace astro::math::orbit
{
    namespace detail
    {
        /** Universal functions of the dimensionless anomaly x. */
        template<floating_point real>
        struct universal_functions
        {
            real u1; /**< x − αU₃ for the velocity update. */
            real u2; /**< x² C(αx²), the scaled second Stumpff function. */
            real u3; /**< x³ S(αx²), the scaled third Stumpff function. */
        };

        /** Signed time residual in the scaled Kepler equation. */
        template<floating_point real>
        [[nodiscard]] constexpr real residual(const universal_functions<real>& functions,
                                              real sigma, real tau)
        {
            const auto& [u1, u2, u3] = functions;
            return u1 + sigma * u2 + u3 - tau;
        }

        template<floating_point real>
        constexpr bool series_term(real z, int k, real& c, real& s, real& dc, real& ds)
        {
            dc *= -z / (k * (k - 1));
            ds *= -z / (k * (k + 1));
            c += dc;
            s += ds;
            return std::abs(dc) <= std::numeric_limits<real>::epsilon() * c;
        }

        template<floating_point real>
        constexpr universal_functions<real> stumpff_series(real x, real z)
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

        template<math::floating_point real>
        constexpr universal_functions<real> conic_functions(real x, real alpha)
        {
            const real root = std::sqrt(std::abs(alpha));
            const real angle = root * x;
            const bool bound = alpha > 0;
            const real u1 = (bound ? std::sin(angle) : std::sinh(angle)) / root;
            const real half = (bound ? std::sin(angle / 2) : std::sinh(angle / 2)) / root;
            return {u1, 2 * half * half, (x - u1) / alpha};
        }

        /** Evaluate the universal functions at anomaly x and inverse semimajor axis alpha. */
        template<floating_point real>
        constexpr universal_functions<real> evaluate_universal(real x, real alpha)
        {
            const real z = alpha * x * x;
            /* Series avoid cancellation near the parabolic limit and for short steps. */
            if (std::abs(z) < real{0.5})
                return stumpff_series(x, z);

            return conic_functions(x, alpha);
        }

        /** Expand the upper anomaly until the time residual changes sign or reaches zero. */
        template<floating_point real>
        constexpr std::pair<real, real> bracket_anomaly(real tau, real alpha, real sigma)
        {
            real lo = 0;
            real hi = std::min(tau, real{1} / std::sqrt(std::max(real{1}, std::abs(alpha))));
            while (residual(evaluate_universal(hi, alpha), sigma, tau) < 0)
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

        /** Tighten the bracket first. Accept a Newton step only inside the new interval. */
        template<floating_point real>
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

        template<floating_point real>
        constexpr bool converged(real error, real tau)
        {
            constexpr real tolerance = 8 * std::numeric_limits<real>::epsilon();
            return std::abs(error) <= tolerance * tau;
        }

        template<math::floating_point real>
        constexpr bool kepler_iteration(real tau, real alpha, real sigma, real& x,
                                        real& lo, real& hi, universal_functions<real>& u)
        {
            u = evaluate_universal(x, alpha);
            const real error = residual(u, sigma, tau);
            if (converged(error, tau))
                return true;
            const real radius = 1 + sigma * u.u1 + (1 - alpha) * u.u2;
            x = refine_anomaly(x, error, radius, lo, hi);
            return false;
        }

        /**
         * Solve U₁ + σU₂ + U₃ = τ for positive time. Newton's derivative is the scaled radius.
         * Fall back to bisection if a Newton step leaves the bracket.
         */
        template<floating_point real>
        constexpr universal_functions<real> solve_kepler(real tau, real alpha, real sigma)
        {
            auto [lo, hi] = bracket_anomaly(tau, alpha, sigma);
            real x = hi;
            universal_functions<real> u{};
            for (int iteration = 0; iteration < 128; ++iteration)
                if (kepler_iteration(tau, alpha, sigma, x, lo, hi, u))
                    return u;
            throw std::runtime_error("Kepler iteration did not converge");
        }

        template<floating_point real>
        constexpr real initial_radius(const vec3<real>& position, const vec3<real>& velocity,
                                      real mu, real dt)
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

        /** A bound orbit repeats every period. Use the nearest equivalent signed time. */
        template<floating_point real>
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

        template<floating_point real>
        constexpr vec3<real> scaled_sum(const vec3<real>& r, const vec3<real>& v, real f, real g)
        {
            const auto& [rx, ry, rz] = r;
            const auto& [vx, vy, vz] = v;
            return {f*rx + g*vx, f*ry + g*vy, f*rz + g*vz};
        }

        template<floating_point real>
        constexpr vec3<real> divide(const vec3<real>& value, real scale)
        {
            const auto& [x, y, z] = value;
            return {x / scale, y / scale, z / scale};
        }

        template<floating_point real>
        constexpr vec3<real> multiply(const vec3<real>& value, real scale)
        {
            const auto& [x, y, z] = value;
            return {scale * x, scale * y, scale * z};
        }

        template<floating_point real>
        constexpr std::pair<vec3<real>, vec3<real>> restore_units(
            const vec3<real>& q, const vec3<real>& w, real r0, real speed)
        {
            const auto pos = multiply(q, r0);
            const auto vel = multiply(w, speed);
            if (!numeric::finite(pos) || !numeric::finite(vel))
            {
                throw std::range_error("Non-finite Kepler drift result");
            }
            return {pos, vel};
        }

        template<floating_point real>
        constexpr std::pair<vec3<real>, vec3<real>> drift_orbit(
            const vec3<real>& r, const vec3<real>& v, real alpha, real tau, real r0, real speed)
        {
            /* Solve for positive elapsed time and restore the direction in the drift coefficients. */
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

        template<math::floating_point real>
        constexpr std::pair<vec3<real>, vec3<real>> propagate_scaled(
            const vec3<real>& position, const vec3<real>& velocity, real r0, real speed, real dt)
        {
            const auto r = divide(position, r0);
            const auto v = divide(velocity, speed);
            /* In units of initial radius and circular speed, the inverse semimajor axis is 2 − v². */
            const real alpha = 2 - vec::dot(v, v);
            const real tau = reduced_time(dt * (speed / r0), alpha);
            if (tau == 0)
                return {position, velocity};
            return drift_orbit(r, v, alpha, tau, r0, speed);
        }
    }

    /**
     * Scale r″ = −μr / |r|³ by initial radius and circular speed. Avoid collisions.
     * Require finite inputs, positive radius and μ. Negative dt reverses time and zero preserves
     * the state.
     * A failed solve or unrepresentable result raises std::runtime_error.
     */
    template<floating_point real>
    [[nodiscard]] constexpr std::pair<vec3<real>, vec3<real>> propagate_kepler(
        const vec3<real>& position, const vec3<real>& velocity, real mu, real dt)
    {
        const real r0 = detail::initial_radius(position, velocity, mu, dt);
        if (dt == 0)
            return {position, velocity};
        const real speed = std::sqrt(mu / r0);
        return detail::propagate_scaled(position, velocity, r0, speed, dt);
    }
}
