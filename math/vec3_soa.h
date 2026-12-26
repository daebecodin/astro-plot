/** @file */
#pragma once

#include "concepts.h"
#include "math/vec3.h"

#include <cstddef>
#include <span>
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace astro
{
    template<math::arithmetic real>
    struct vec3_soa;

    /** Check all three coordinate lengths, including empty arrays. */
    template<math::arithmetic real>
    [[nodiscard]] constexpr bool equal_dimensions(const vec3_soa<real>& values) noexcept
    {
        const auto& [x, y, z] = values;
        return x.size() == y.size() && y.size() == z.size();
    }

    /** Check that a complete vector exists at idx in a consistent field. */
    template<math::arithmetic real>
    [[nodiscard]] constexpr bool valid_index(const vec3_soa<real>& values, std::size_t idx) noexcept
    {
        return equal_dimensions(values) && idx < values.size();
    }

    namespace math::detail
    {
        /** Visit matching coordinate arrays in x, y, z order without copying the fields. */
        template<typename Function, typename... Fields>
        constexpr void for_each_axis(Function&& apply, Fields&... fields)
        {
            apply(fields.x...);
            apply(fields.y...);
            apply(fields.z...);
        }

        /** Grow from zero to one, then double up to the array limit. */
        [[nodiscard]] constexpr std::size_t next_capacity(std::size_t current, std::size_t maximum)
        {
            const bool at_limit = current >= maximum;
            if (at_limit)
                throw std::length_error("Vec3SoA at maximum capacity");

            if (current == 0)
                return 1;

            return current > maximum / 2 ? maximum : current * 2;
        }
    }

    /** Borrow parallel coordinate ranges until their backing storage changes. */
    template<math::arithmetic real>
    struct vec3_soa_view
    {
        std::span<const real> x, y, z;

        [[nodiscard]] constexpr vec3<real> at(std::size_t index) const
        {
            const bool valid = index < x.size() && index < y.size() && index < z.size();
            if (!valid)
                throw std::out_of_range("Vec3SoA view index out of range");
            return {x[index], y[index], z[index]};
        }
    };

    /** Index i represents (x[i], y[i], z[i]). Keep all three arrays the same length. */
    template<math::arithmetic real>
    struct vec3_soa
    {
        std::vector<real> x; /**< X coordinates in vector order. */
        std::vector<real> y; /**< Y coordinates in vector order. */
        std::vector<real> z; /**< Z coordinates in vector order. */

        /** Count x entries. Use equal_dimensions() to verify the other arrays. */
        constexpr std::size_t size() const noexcept
        {
            return x.size();
        }

        /** Preserve existing entries and zero any new coordinates. */
        constexpr void resize(std::size_t n)
        {
            reserve(n);
            x.resize(n);
            y.resize(n);
            z.resize(n);
        }

        /** Check that all three arrays have the same length. */
        constexpr bool equal_dimensions() const noexcept
        {
            return astro::equal_dimensions(*this);
        }

        /** Reserve room for n complete vectors without changing the size. */
        constexpr void reserve(std::size_t n)
        {
            x.reserve(n);
            y.reserve(n);
            z.reserve(n);
        }

        /** Borrow count complete vectors starting at offset. */
        [[nodiscard]] constexpr vec3_soa_view<real> view(std::size_t offset,
                                                         std::size_t count) const&
        {
            const bool fits = offset <= size() && count <= size() - offset;
            if (!equal_dimensions() || !fits)
                throw std::out_of_range("Invalid Vec3SoA view");
            return {std::span(x).subspan(offset, count), std::span(y).subspan(offset, count),
                    std::span(z).subspan(offset, count)};
        }

        vec3_soa_view<real> view(std::size_t, std::size_t) const && = delete;

        /** Reserve every axis before writing. Self-append needs an independent source. */
        constexpr void append(const vec3_soa& other)
        {
            if (this == &other)
                return append(vec3_soa(other));
            prepare_append(other);
            const auto& [xs, ys, zs] = other;
            x.insert(x.end(), xs.begin(), xs.end());
            y.insert(y.end(), ys.begin(), ys.end());
            z.insert(z.end(), zs.begin(), zs.end());
        }

        /** Copy one vector. Each coordinate array must contain idx. */
        constexpr vec3<real> at(std::size_t idx) const
        {
            return {x.at(idx), y.at(idx), z.at(idx)};
        }

        /** Require matching coordinate lengths and an index within them. */
        constexpr bool valid_index(std::size_t idx) const noexcept
        {
            return astro::valid_index(*this, idx);
        }

        /** Reject inconsistent array lengths or an out-of-range index before writing. */
        constexpr void set(std::size_t idx, const vec3<real>& val)
        {
            const auto& [px, py, pz] = val;

            if (!astro::valid_index(*this, idx))
            {
                throw std::out_of_range("Vec3SoA index out of range");
            }

            x[idx] = px;
            y[idx] = py;
            z[idx] = pz;
        }

        /** Capacity is the smallest of the three coordinate capacities. */
        constexpr std::size_t capacity() const noexcept
        {
            return std::min({x.capacity(), y.capacity(), z.capacity()});
        }

        /** Reserve all three coordinates before appending to avoid a partial vector. */
        constexpr void push_back(const vec3<real>& val)
        {
            if (!astro::equal_dimensions(*this))
            {
                throw std::logic_error("Vec3SoA component sizes must match");
            }

            if (size() == capacity())
            {
                reserve(math::detail::next_capacity(capacity(), x.max_size()));
            }

            const auto& [px, py, pz] = val;
            x.push_back(px);
            y.push_back(py);
            z.push_back(pz);
        }

        private:
            constexpr void prepare_append(const vec3_soa& other)
            {
                const bool compatible = equal_dimensions() && other.equal_dimensions();
                if (!compatible)
                    throw std::invalid_argument("Vec3SoA component sizes must match");
                if (other.size() > x.max_size() - size())
                    throw std::length_error("Vec3SoA at maximum capacity");
                const auto required = size() + other.size();
                if (required > capacity())
                    reserve(
                        std::max(required, math::detail::next_capacity(capacity(), x.max_size())));
            }
    };
}
