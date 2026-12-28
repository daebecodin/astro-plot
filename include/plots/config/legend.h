/** @file
 * Where the legend goes, how it looks and how it reacts to the mouse.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "color.h"

#include <optional>

namespace plots
{
enum class position
{
    top_left,
    top,
    top_right,
    left,
    center,
    right,
    bottom_left,
    bottom,
    bottom_right
};
using enum position; /* plots::bottom_left is short enough for the options of a legend or an inset. */

/** The legend of a figure, or the shared one of a matrix. */
struct legend
{
    plots::position position{top_right}; /**< Inside the plot. */
    bool horizontal{};                   /**< Put the entries into a row. */
    bool interactive{true};              /**< Hide and show an item with a click on its entry. */
    bool highlight{true};                /**< Highlight the entry under the mouse. */
    std::optional<rgb> background{}, border{};
    float padding{5}, spacing{6}; /**< Around the entries and between them, in pixels. */
    std::optional<float> size{};  /**< Height of the text in pixels. */

    /// Compare every setting, for example with a default legend.
    constexpr bool operator==(const legend &) const = default;

    /// Check the sizes.
    constexpr void validate() const
    {
        detail::throw_if(!detail::nonnegative(padding) || !detail::nonnegative(spacing) ||
                             (size && !detail::positive(*size)),
                         "Invalid pixel dimension");
    }
};
} // namespace plots
