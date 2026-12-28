#pragma once

#include "series.h"

#include <array>
#include <cstddef>

namespace plots::detail
{
/** Read one sample per axis. Flat data has no third axis, so its z is 0. */
[[nodiscard]] constexpr std::array<double, 3> sample_at(const std::array<samples, 3> &axes, std::size_t i)
{
    const auto &[x, y, z] = axes;
    return {x[i], y[i], z.empty() ? 0 : z[i]};
}

/** Coordinate order is always x, y, z. A 2D series leaves z empty. */
struct curve
{
    std::string label;
    series x, y, z;

    /** Borrow contiguous coordinates for the numerical renderer. */
    [[nodiscard]] std::array<samples, 3> coordinates() const & noexcept
    {
        return {x.values(), y.values(), z.values()};
    }
    std::array<samples, 3> coordinates() const && = delete;
};
} // namespace plots::detail
