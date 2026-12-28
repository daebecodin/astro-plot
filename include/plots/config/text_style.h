/** @file
 * How the text of a note looks.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "color.h"

#include <array>
#include <cmath>
#include <optional>

namespace plots
{
/** How a note looks. Without a color or size, it follows the theme. */
struct text_style
{
    std::optional<rgb> color{}, background{}, border{};
    std::optional<float> size{};          /**< Height of the text in pixels. */
    std::array<float, 2> offset{10, -10}; /**< From the point to the nearest edge of the text, in pixels, y down. */
    float angle{};                        /**< In degrees, counterclockwise. */
    float opacity{1};                     /**< Of the text, arrow, background and border, from 0 to 1. */
    bool arrow{};                         /**< Draw an arrow from the text to the point. */

    /// Check every field that is set.
    constexpr void validate() const
    {
        const auto [dx, dy] = offset;
        detail::throw_if(size && !detail::positive(*size), "Expected a finite positive text size");
        detail::throw_if(!std::isfinite(angle), "Expected a finite angle");
        detail::throw_if(!std::isfinite(dx) || !std::isfinite(dy), "Expected finite annotation offsets");
        detail::throw_if(!detail::unit_interval(opacity), "Expected text opacity between 0 and 1");
    }
};
} // namespace plots
