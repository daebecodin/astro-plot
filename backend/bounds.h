/** @file
 * Find the space that the data of a figure needs, for every backend.
 */
#pragma once

#include "figure.h"
#include "plots/primitives/quiver.h"

#include <cmath>
#include <cstddef>
#include <ranges>

namespace plots::detail
{
/** Accumulate one coordinate across datasets and panes, ignoring gaps and infinities. */
inline void extend_bounds(limits &bounds, const figure &fig, std::size_t dimension)
{
    for (const auto &[item, settings] : std::views::zip(fig.lines(), fig.styles()))
    {
        if (settings.arrows)
        {
            extend(bounds, settings.arrows->extent()[dimension]);
            continue;
        }
        for (const auto coords = item->coordinates(); double value : coords[dimension])
        {
            if (std::isfinite(value))
            {
                extend(bounds, value);
            }
        }
    }
}
} // namespace plots::detail
