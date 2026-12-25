/** @file */
/* The caller owns and seeds the random engine. Deterministic transforms take samples directly. */
#pragma once

#include "concepts.h"

#include "numerical.h"
#include "vec2.h"
#include "vec3.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <numeric>
#include <random>
#include <span>
#include <stdexcept>
#include <vector>

namespace math::stats
{
    namespace detail
    {
        template<Real real>
        constexpr void check_height(real z)
        {
            if (!math::numeric::finite(z))
                throw std::invalid_argument("Cartesian height must be finite");
        }

        /** Finite bounds with 0 ≤ r_min ≤ r_max. */
        template<math::Real real>
        constexpr bool valid_annulus_bounds(real r_min, real r_max)
        {
            return math::numeric::nonnegative_finite(r_min) &&
                math::numeric::nonnegative_finite(r_max) &&
                math::numeric::less_than_or_equal(r_min, r_max);
        }

        /** The inverse power law requires 0 < r_min ≤ r_max. */
        template<math::Real real>
        constexpr bool valid_power_law_bounds(real r_min, real r_max)
        {
            return math::numeric::all_positive_finite(r_min, r_max) &&
                math::numeric::less_than_or_equal(r_min, r_max);
        }

        /** Deterministic transforms accept both endpoints of [0, 1]. */
        template<math::Real real>
        constexpr bool valid_unit_sample(real u)
        {
            return math::numeric::in_closed_range(u, real{0}, real{1});
        }

        /** Require a nonnegative radius and a finite angle in radians. */
        template<math::Real real>
        constexpr bool valid_polar_coordinates(real radius, real angle)
        {
            return math::numeric::nonnegative_finite(radius) && math::numeric::finite(angle);
        }

        /** Require a finite mean and a positive, finite standard deviation. */
        template<math::Real real>
        constexpr bool valid_gaussian_parameters(real mean, real sigma)
        {
            return math::numeric::finite(mean) && math::numeric::positive_finite(sigma);
        }

        /** Statistics require at least one observation and all values must be finite. */
        template<math::Real real>
        constexpr bool valid_observations(std::span<const real> values)
        {
            return math::numeric::positive(values.size()) &&
                std::ranges::all_of(values, [](real value) constexpr
                        {
                        return math::numeric::finite(value);
                        });
        }

        /** An even sample count has two middle values. */
        constexpr bool even_count(std::size_t count)
        {
            return math::numeric::zero(std::modulus<std::size_t>{}(count, std::size_t{2}));
        }

        template<math::Real real>
        constexpr void check_annulus_bounds(real r_min, real r_max)
        {
            if (!valid_annulus_bounds(r_min, r_max))
                throw std::invalid_argument("Annulus radii must be finite, nonnegative and ordered");
        }

        template<math::Real real>
        constexpr void check_power_law_bounds(real r_min, real r_max)
        {
            if (!valid_power_law_bounds(r_min, r_max))
                throw std::invalid_argument("Power-law radii must be finite, positive and ordered");
        }

        template<math::Real real>
        constexpr void check_gaussian_parameters(real mean, real sigma)
        {
            if (!valid_gaussian_parameters(mean, sigma))
                throw std::invalid_argument("Gaussian mean must be finite and sigma must be finite and positive");
        }

        template<math::Real real>
        constexpr void check_unit_sample(real u)
        {
            if (!valid_unit_sample(u))
                throw std::invalid_argument("Uniform sample must be in [0, 1]");
        }

        template<math::Real real>
        constexpr void check_observations(std::span<const real> values)
        {
            if (!valid_observations(values))
                throw std::invalid_argument("Statistics require a nonempty collection of finite values");
        }
    }

    /* Deterministic sampling transformations. */

    /** Sample uniformly by area. r² = r_min² + u(r_max² − r_min²). */
    template<math::Real real>
    constexpr real annulus_radius(real r_min, real r_max, real u)
    {
        detail::check_annulus_bounds(r_min, r_max);
        detail::check_unit_sample(u);

        /* hypot avoids overflowing the squared radii for large distance scales. */
        return std::hypot(r_min * std::sqrt(real{1} - u), r_max * std::sqrt(u));
    }

    /** Azimuth in radians, θ = 2πu. */
    template<math::Real real>
    constexpr real azimuth(real u)
    {
        detail::check_unit_sample(u);
        return real{2} * std::numbers::pi_v<real> * u;
    }

    /** Polar to Cartesian in radians, (x, y) = (r cos θ, r sin θ). */
    template<math::Real real>
    constexpr Vec2<real> polar_to_cartesian(real radius, real angle)
    {
        if (!detail::valid_polar_coordinates(radius, angle))
            throw std::invalid_argument("Invalid polar coordinates");

        return {radius * std::cos(angle), radius * std::sin(angle)};
    }

    /** Keep the supplied height above the xy-plane. */
    template<math::Real real>
    constexpr Vec3<real> polar_to_cartesian(real radius, real angle, real z)
    {
        detail::check_height(z);

        auto [x, y] = polar_to_cartesian(radius, angle);
        return {x, y, z};
    }

    /** For density proportional to r^(-3/2), interpolate 1/√r uniformly and invert. */
    template<math::Real real>
    constexpr real power_law_radius(real r_min, real r_max, real u)
    {
        detail::check_power_law_bounds(r_min, r_max);
        detail::check_unit_sample(u);

        real inverse_root_min { real{1} / std::sqrt(r_min) };
        real inverse_root_max { real{1} / std::sqrt(r_max) };
        real inverse_root { std::lerp(inverse_root_min, inverse_root_max, u) };
        return math::numeric::inv_square(inverse_root);
    }

    /** Transform a standard normal sample z into x = μ + σz. */
    template<math::Real real>
    constexpr real gaussian_transform(real mean, real sigma, real standard_sample)
    {
        detail::check_gaussian_parameters(mean, sigma);
        if (!math::numeric::finite(standard_sample))
            throw std::invalid_argument("Standard normal sample must be finite");

        return mean + sigma * standard_sample;
    }

    /* Runtime random sampling. The caller supplies and owns the engine. */

    /** Draw u from [0, 1). */
    template<math::Real real, std::uniform_random_bit_generator generator>
    real uniform_sample(generator& engine)
    {
        std::uniform_real_distribution<real> uniform {real{0}, real{1}};
        return uniform(engine);
    }

    /** Draw a radius uniformly by annulus area. */
    template<math::Real real, std::uniform_random_bit_generator generator>
    real sample_annulus_radius(real r_min, real r_max, generator& engine)
    {
        detail::check_annulus_bounds(r_min, r_max);
        return annulus_radius(r_min, r_max, uniform_sample<real>(engine));
    }

    /** Draw an angle in [0, 2π). */
    template<math::Real real, std::uniform_random_bit_generator generator>
    real sample_azimuth(generator& engine)
    {
        return azimuth(uniform_sample<real>(engine));
    }

    /** Draw radius and azimuth independently for uniform area density. */
    template<math::Real real, std::uniform_random_bit_generator generator>
    Vec2<real> sample_annulus_position(real r_min, real r_max, generator& engine)
    {
        real radius { sample_annulus_radius(r_min, r_max, engine) };
        real angle { sample_azimuth<real>(engine) };
        return polar_to_cartesian(radius, angle);
    }

    /** Sample the same annulus at a fixed height. */
    template<math::Real real, std::uniform_random_bit_generator generator>
    Vec3<real> sample_annulus_position(real r_min, real r_max, real z, generator& engine)
    {
        detail::check_height(z);

        auto [x, y] = sample_annulus_position(r_min, r_max, engine);
        return {x, y, z};
    }

    /** Draw a radius with density proportional to r^(-3/2). */
    template<math::Real real, std::uniform_random_bit_generator generator>
    real power_law_sample(real r_min, real r_max, generator& engine)
    {
        detail::check_power_law_bounds(r_min, r_max);
        return power_law_radius(r_min, r_max, uniform_sample<real>(engine));
    }

    /** Draw a Gaussian sample with standard deviation sigma. */
    template<math::Real real, std::uniform_random_bit_generator generator>
    real gaussian_sample(real mean, real sigma, generator& engine)
    {
        detail::check_gaussian_parameters(mean, sigma);
        std::normal_distribution<real> normal {real{0}, real{1}};
        return gaussian_transform(mean, sigma, normal(engine));
    }

    /* Descriptive statistics. */

    /** Arithmetic mean, Σxᵢ / N. */
    template<math::Real real>
    constexpr real mean(std::span<const real> values)
    {
        detail::check_observations(values);
        real sum { std::accumulate(values.begin(), values.end(), real{}) };
        return sum / static_cast<real>(values.size());
    }

    /** Sort a copy and average the middle pair for even counts. */
    template<math::Real real>
    constexpr real median(std::span<const real> values)
    {
        detail::check_observations(values);
        std::vector<real> sorted(values.begin(), values.end());
        std::sort(sorted.begin(), sorted.end());

        std::size_t middle { sorted.size() / std::size_t{2} };
        if (detail::even_count(sorted.size()))
            return std::midpoint(sorted[middle - 1], sorted[middle]);

        return sorted[middle];
    }

    /** Population variance, Σ(xᵢ − μ)² / N. */
    template<math::Real real>
    constexpr real variance(std::span<const real> values)
    {
        real average { mean(values) };
        real squared_deviations { std::transform_reduce(values.begin(), values.end(), real{},
                std::plus<real>{}, [average](real value) constexpr
                {
                real deviation { value - average };
                return deviation * deviation;
                }) };

        return squared_deviations / static_cast<real>(values.size());
    }

    /** Population standard deviation, √variance. */
    template<math::Real real>
    constexpr real standard_deviation(std::span<const real> values)
    {
        return std::sqrt(variance(values));
    }
}
