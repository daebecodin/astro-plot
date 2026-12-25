/**
 * @file distribution.h
 * @brief Probability sampling and descriptive statistics.
 * @details Sampling is separated into two stages. Random-number generation
 * uses a caller-owned engine and standard-library distributions at runtime.
 * Deterministic transformations accept samples as ordinary arguments and are
 * declared constexpr, which permits tests with fixed inputs. Actual constant
 * evaluation depends on the standard-library math functions used by each
 * transformation. No sampling function owns or seeds a random engine.
 */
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

        /** @brief Check whether annulus radii are finite, nonnegative and ordered. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_annulus_bounds(real r_min, real r_max)
            {
                return math::numeric::nonnegative_finite(r_min) &&
                    math::numeric::nonnegative_finite(r_max) &&
                    math::numeric::less_than_or_equal(r_min, r_max);
            }

        /** @brief Check whether power-law radius bounds are finite, positive and ordered. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_power_law_bounds(real r_min, real r_max)
            {
                return math::numeric::all_positive_finite(r_min, r_max) &&
                    math::numeric::less_than_or_equal(r_min, r_max);
            }

        /** @brief Check whether a deterministic uniform sample belongs to the unit interval. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_unit_sample(real u)
            {
                return math::numeric::in_closed_range(u, real{0}, real{1});
            }

        /** @brief Check whether a polar radius and angle define a finite position. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_polar_coordinates(real radius, real angle)
            {
                return math::numeric::nonnegative_finite(radius) && math::numeric::finite(angle);
            }

        /** @brief Check whether the Gaussian parameters define a valid normal distribution. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_gaussian_parameters(real mean, real sigma)
            {
                return math::numeric::finite(mean) && math::numeric::positive_finite(sigma);
            }

        /** @brief Check whether a statistical collection is nonempty and finite. */
        template<typename real>
            requires math::Real<real>
            constexpr bool valid_observations(std::span<const real> values)
            {
                return math::numeric::positive(values.size()) &&
                    std::ranges::all_of(values, [](real value) constexpr
                            {
                            return math::numeric::finite(value);
                            });
            }

        /** @brief Check whether the number of observations is even. */
        constexpr bool even_count(std::size_t count)
        {
            return math::numeric::zero(std::modulus<std::size_t>{}(count, std::size_t{2}));
        }

        template<typename real>
            requires math::Real<real>
            constexpr void check_annulus_bounds(real r_min, real r_max)
            {
                if (!valid_annulus_bounds(r_min, r_max))
                    throw std::invalid_argument("Annulus radii must be finite, nonnegative and ordered");
            }

        template<typename real>
            requires math::Real<real>
            constexpr void check_power_law_bounds(real r_min, real r_max)
            {
                if (!valid_power_law_bounds(r_min, r_max))
                    throw std::invalid_argument("Power-law radii must be finite, positive and ordered");
            }

        template<typename real>
            requires math::Real<real>
            constexpr void check_gaussian_parameters(real mean, real sigma)
            {
                if (!valid_gaussian_parameters(mean, sigma))
                    throw std::invalid_argument("Gaussian mean must be finite and sigma must be finite and positive");
            }

        template<typename real>
            requires math::Real<real>
            constexpr void check_unit_sample(real u)
            {
                if (!valid_unit_sample(u))
                    throw std::invalid_argument("Uniform sample must be in [0, 1]");
            }

        template<typename real>
            requires math::Real<real>
            constexpr void check_observations(std::span<const real> values)
            {
                if (!valid_observations(values))
                    throw std::invalid_argument("Statistics require a nonempty collection of finite values");
            }
    }

    // Deterministic sampling transformations.

    /**
     * @brief Transform a uniform sample into an area-uniform annulus radius.
     * @param r_min,r_max Inner and outer radii.
     * @param u Uniform sample in [0, 1].
     * @return Sampled radius.
     * \f[ r=\sqrt{r_{min}^2+u(r_{max}^2-r_{min}^2)} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real annulus_radius(real r_min, real r_max, real u)
        {
            detail::check_annulus_bounds(r_min, r_max);
            detail::check_unit_sample(u);

            // hypot avoids overflowing the squared radii for large distance scales.
            return std::hypot(r_min * std::sqrt(real{1} - u), r_max * std::sqrt(u));
        }

    /**
     * @brief Transform a uniform sample into an azimuthal angle in radians.
     * @param u Uniform sample in [0, 1].
     * @return Azimuth in radians.
     * \f[ \theta=2\pi u \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real azimuth(real u)
        {
            detail::check_unit_sample(u);
            return real{2} * std::numbers::pi_v<real> * u;
        }

    /**
     * @brief Convert polar coordinates into a 2D Cartesian position.
     * @param radius Nonnegative radius.
     * @param angle Azimuth in radians.
     * @return Cartesian position.
     * \f[ (x,y)=(r\cos\theta,r\sin\theta) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec2<real> polar_to_cartesian(real radius, real angle)
        {
            if (!detail::valid_polar_coordinates(radius, angle))
                throw std::invalid_argument("Invalid polar coordinates");

            return {radius * std::cos(angle), radius * std::sin(angle)};
        }

    /**
     * @brief Convert polar coordinates and a height into a 3D Cartesian position.
     * @param radius Nonnegative radius.
     * @param angle Azimuth in radians.
     * @param z Height above the xy-plane.
     * @return Cartesian position.
     * \f[ (x,y,z)=(r\cos\theta,r\sin\theta,z) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr Vec3<real> polar_to_cartesian(real radius, real angle, real z)
        {
            detail::check_height(z);

            auto [x, y] = polar_to_cartesian(radius, angle);
            return {x, y, z};
        }

    /**
     * @brief Transform a uniform sample into a radius distributed as r to the power -3/2.
     * @param r_min,r_max Positive inner and outer radii.
     * @param u Uniform sample in [0, 1].
     * @return Sampled radius.
     * \f[ r=\left[r_{min}^{-1/2}+u(r_{max}^{-1/2}-r_{min}^{-1/2})\right]^{-2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real power_law_radius(real r_min, real r_max, real u)
        {
            detail::check_power_law_bounds(r_min, r_max);
            detail::check_unit_sample(u);

            real inverse_root_min { real{1} / std::sqrt(r_min) };
            real inverse_root_max { real{1} / std::sqrt(r_max) };
            real inverse_root { std::lerp(inverse_root_min, inverse_root_max, u) };
            return math::numeric::inv_square(inverse_root);
        }

    /**
     * @brief Scale and shift a standard normal sample.
     * @param mean Gaussian mean.
     * @param sigma Positive standard deviation.
     * @param standard_sample Sample from the standard normal distribution.
     * @return Transformed Gaussian sample.
     * \f[ x=\mu+\sigma z, \qquad z\sim\mathcal{N}(0,1) \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real gaussian_transform(real mean, real sigma, real standard_sample)
        {
            detail::check_gaussian_parameters(mean, sigma);
            if (!math::numeric::finite(standard_sample))
                throw std::invalid_argument("Standard normal sample must be finite");

            return mean + sigma * standard_sample;
        }

    // Runtime random sampling. The caller supplies and owns the engine.

    /** @brief Generate a uniform random sample in [0, 1). */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        real uniform_sample(generator& engine)
        {
            std::uniform_real_distribution<real> uniform {real{0}, real{1}};
            return uniform(engine);
        }

    /** @brief Sample an area-uniform annulus radius using a random engine. */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        real sample_annulus_radius(real r_min, real r_max, generator& engine)
        {
            detail::check_annulus_bounds(r_min, r_max);
            return annulus_radius(r_min, r_max, uniform_sample<real>(engine));
        }

    /** @brief Sample an azimuth uniformly in radians using a random engine. */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        real sample_azimuth(generator& engine)
        {
            return azimuth(uniform_sample<real>(engine));
        }

    /**
     * @brief Sample a 2D position uniformly over the area of an annulus.
     * @details Radius and azimuth use independent draws from the supplied engine.
     */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        Vec2<real> sample_annulus_position(real r_min, real r_max, generator& engine)
        {
            real radius { sample_annulus_radius(r_min, r_max, engine) };
            real angle { sample_azimuth<real>(engine) };
            return polar_to_cartesian(radius, angle);
        }

    /** @brief Sample a 3D annulus position at the supplied height. */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        Vec3<real> sample_annulus_position(real r_min, real r_max, real z, generator& engine)
        {
            detail::check_height(z);

            auto [x, y] = sample_annulus_position(r_min, r_max, engine);
            return {x, y, z};
        }

    /** @brief Sample a radius from the fixed power-law distribution proportional to r^(-3/2). */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        real power_law_sample(real r_min, real r_max, generator& engine)
        {
            detail::check_power_law_bounds(r_min, r_max);
            return power_law_radius(r_min, r_max, uniform_sample<real>(engine));
        }

    /**
     * @brief Sample a Gaussian distribution using the supplied random engine.
     * @details Callers sampling repeatedly can also keep their own standard
     * normal distribution and pass its samples to gaussian_transform.
     * \f[ X\sim\mathcal{N}(\mu,\sigma^2) \f]
     */
    template<typename real, typename generator>
        requires math::Real<real> && std::uniform_random_bit_generator<generator>
        real gaussian_sample(real mean, real sigma, generator& engine)
        {
            detail::check_gaussian_parameters(mean, sigma);
            std::normal_distribution<real> normal {real{0}, real{1}};
            return gaussian_transform(mean, sigma, normal(engine));
        }

    // Descriptive statistics.

    /**
     * @brief Compute the arithmetic mean of a collection.
     * @param values Nonempty collection of finite observations.
     * @return Arithmetic mean.
     * \f[ \mu=\frac{1}{N}\sum_{i=1}^N x_i \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real mean(std::span<const real> values)
        {
            detail::check_observations(values);
            real sum { std::accumulate(values.begin(), values.end(), real{}) };
            return sum / static_cast<real>(values.size());
        }

    /**
     * @brief Compute the median using a sorted copy of the observations.
     * @param values Nonempty collection of finite observations.
     * @return Middle value or midpoint of the two middle values.
     * \f[
     * \operatorname{median}(x)=
     * \begin{cases}
     * x_{\lfloor N/2\rfloor}, & N\text{ odd} \\
     * (x_{N/2-1}+x_{N/2})/2, & N\text{ even}
     * \end{cases}
     * \f]
     */
    template<typename real>
        requires math::Real<real>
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

    /**
     * @brief Compute the population variance.
     * @param values Nonempty collection of finite observations.
     * @return Population variance (divided by N).
     * \f[ \sigma^2=\frac{1}{N}\sum_{i=1}^N(x_i-\mu)^2 \f]
     */
    template<typename real>
        requires math::Real<real>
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

    /**
     * @brief Compute the population standard deviation.
     * @param values Nonempty collection of finite observations.
     * @return Population standard deviation.
     * \f[ \sigma=\sqrt{\sigma^2} \f]
     */
    template<typename real>
        requires math::Real<real>
        constexpr real standard_deviation(std::span<const real> values)
        {
            return std::sqrt(variance(values));
        }
}
