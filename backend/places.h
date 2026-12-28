/** @file
 * Place legends and insets in a plot, for every backend.
 */
#pragma once

#include "figure.h"

#include <algorithm>
#include <array>
#include <utility>

namespace plots::detail
{
/** Column and row of a place among the nine of a plot, counted from the top left. */
struct grid_cell
{
    int column, row;
};

/// Find the column and row of a place.
[[nodiscard]] constexpr grid_cell cell_of(position place) noexcept
{
    constexpr int columns = 3;
    const int index = std::to_underlying(place);
    return {index % columns, index / columns};
}

/// Return the chosen place of a legend, or the first free one if an inset is there.
[[nodiscard]] inline position legend_corner(const figure &fig)
{
    using enum position;
    const auto free = [&](position corner) {
        return !std::ranges::contains(fig.insets(), corner,
                                      [](const inset_target &inset) { return inset.options.position; });
    };
    const auto chosen = fig.legend_options().location();
    if (free(chosen))
    {
        return chosen;
    }
    constexpr std::array places{top_right, top_left, bottom_right, bottom_left, right, left, top, bottom, center};
    const auto place = std::ranges::find_if(places, free);
    return place == places.end() ? chosen : *place;
}
} // namespace plots::detail
