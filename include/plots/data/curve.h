#pragma once

#include "series.h"

#include <array>

namespace plots::detail
{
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
