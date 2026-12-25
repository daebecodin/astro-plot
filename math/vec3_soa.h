/**
 * @file vec3_soa.h
 * @brief Structure-of-arrays storage for three-dimensional vectors.
 */
#pragma once

#include "concepts.h"
#include "math/vec3.h"

#include <cstddef>
#include <vector>
#include <stdexcept>
#include <algorithm>

template<math::Arithmetic real>
struct Vec3SoA;

/// @brief Check all three coordinate lengths, including empty arrays.
template<math::Arithmetic real>
[[nodiscard]] constexpr bool equal_dimensions(const Vec3SoA<real>& values) noexcept
{
    const auto& [x, y, z] = values;
    return x.size() == y.size() && y.size() == z.size();
}

/// @brief Check that a complete vector exists at idx in a consistent field.
template<math::Arithmetic real>
[[nodiscard]] constexpr bool valid_index(const Vec3SoA<real>& values, std::size_t idx) noexcept
{
    return equal_dimensions(values) && idx < values.size();
}

namespace math::detail
{
    /**
     * @brief Grow from zero to one, then double without exceeding the array limit.
     * @throws std::length_error If no further growth is possible.
     */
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

/**
 * @brief Stores each coordinate in a separate contiguous array.
 * @tparam real Arithmetic type of each coordinate.
 *
 * Index \f$i\f$ identifies the vector \f$(x_i, y_i, z_i)\f$ across all three arrays.
 * Keep the arrays equal in length when modifying them directly.
 */
template<math::Arithmetic real>
struct Vec3SoA
{
    std::vector<real> x; ///< X coordinates in vector order.
    std::vector<real> y; ///< Y coordinates in vector order.
    std::vector<real> z; ///< Z coordinates in vector order.

    /**
     * @brief Count stored vectors using the x array.
     * @return Length of x. Use equal_dimensions() to check the other arrays.
     */
    constexpr std::size_t size() const noexcept
    {
        return x.size();
    }

    /**
     * @brief Resize all three arrays, preserving retained values and zeroing new entries.
     * @param n Desired number of vectors.
     * @throws std::length_error If n exceeds the maximum array size.
     * @throws std::bad_alloc If storage allocation fails.
     */
    constexpr void resize(std::size_t n)
    {
        reserve(n);
        x.resize(n);
        y.resize(n);
        z.resize(n);
    }

    /**
     * @brief Check the coordinate array lengths.
     * @return True when all three lengths match, including when all are zero.
     */
    constexpr bool equal_dimensions() const noexcept
    {
        return ::equal_dimensions(*this);
    }

    /**
     * @brief Reserve space in each coordinate array while preserving its size.
     * @param n Minimum capacity in complete vectors.
     * @throws std::length_error If n exceeds the maximum array size.
     * @throws std::bad_alloc If storage allocation fails.
     */
    constexpr void reserve(std::size_t n)
    {
        x.reserve(n);
        y.reserve(n);
        z.reserve(n);
    }

    /**
     * @brief Read one vector by value.
     * @param idx Zero-based vector index.
     * @return A copy of the three coordinates at idx.
     * @throws std::out_of_range If any array lacks the requested index.
     */
    constexpr Vec3<real> at(std::size_t idx) const
    {
        return {x.at(idx), y.at(idx), z.at(idx)};
    }

    /**
     * @brief Check whether a vector can be updated at the given index.
     * @param idx Zero-based vector index.
     * @return True if all array lengths match and idx is less than size().
     */
    constexpr bool valid_index(std::size_t idx) const noexcept
    {
        return ::valid_index(*this, idx);
    }

    /**
     * @brief Replace the three coordinates of an existing vector.
     * @param idx Zero-based vector index.
     * @param val Replacement coordinates.
     * @throws std::out_of_range If the array lengths differ or idx is out of range.
     */
    constexpr void set(std::size_t idx, const Vec3<real>& val)
    {
        const auto& [px, py, pz] = val;

        if (!::valid_index(*this, idx))
        {
            throw std::out_of_range("Vec3SoA index out of range");
        }

        x[idx] = px;
        y[idx] = py;
        z[idx] = pz;
    }

    /**
     * @brief Find the total number of vectors that fit before any array must grow.
     * @return The smallest of the three coordinate array capacities.
     */
    constexpr std::size_t capacity() const noexcept
    {
        return std::min({x.capacity(), y.capacity(), z.capacity()});
    }

    /**
     * @brief Append one vector, reserving space for all components before insertion.
     * @param val Coordinates to append.
     * @throws std::logic_error If the coordinate array lengths differ.
     * @throws std::length_error If the collection has reached its maximum size.
     * @throws std::bad_alloc If storage allocation fails.
     */
    constexpr void push_back(const Vec3<real>& val)
    {
        if (!::equal_dimensions(*this))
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
};
