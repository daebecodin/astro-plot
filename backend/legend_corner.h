/** @file
 * Find a place for a legend that no inset covers, for every backend.
 */
#pragma once

#include "figure.h"

#include <algorithm>

namespace plots::detail
{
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
