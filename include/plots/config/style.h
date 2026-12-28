/** @file
 * How lines and markers look.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "color.h"
#include "defaults.h"
#include "marker.h"
#include "pattern.h"

#include <optional>

namespace plots
{
/**
 * How a line and its markers look. A field that is left out comes from the data or the theme.
 *
 *   fig.line("Orbit", x, y, {.color = plots::red, .width = 4});
 */
struct style
{
    std::optional<rgb> color{};     /**< Of the line, and of markers without colors of their own. */
    std::optional<float> width{};   /**< Of the line, in pixels. */
    std::optional<float> opacity{}; /**< From 0 to 1. Markers use it as well, unless they have their own. */
    std::optional<plots::pattern> pattern{};
    std::optional<plots::marker> marker{};
    std::optional<float> marker_size{}; /**< A radius in pixels. */
    std::optional<rgb> marker_fill{}, marker_edge{};
    std::optional<float> marker_width{}; /**< Of the outline, in pixels. */
    std::optional<float> marker_opacity{};
    std::optional<int> marker_every{}, marker_offset{}; /**< Mark the samples offset, offset + every, ... */
    std::optional<bool> hollow{};                       /**< Draw closed markers without a fill. */

    /// Check whether closed markers have no fill.
    [[nodiscard]] constexpr bool is_hollow() const noexcept
    {
        return hollow.value_or(false);
    }

    /// Check every field that is set.
    constexpr void validate() const
    {
        const auto invalid = [](const auto &field, auto valid) { return field && !valid(*field); };
        constexpr auto size = [](float pixels) { return detail::positive(pixels); };
        constexpr auto share = [](float value) { return detail::unit_interval(value); };
        detail::throw_if(invalid(width, size), "Line width must be finite and positive");
        detail::throw_if(invalid(opacity, share), "Opacity must be between 0 and 1");
        detail::throw_if(invalid(marker_size, size), "Marker radius must be finite and positive");
        detail::throw_if(invalid(marker_width, size), "Marker width must be finite and positive");
        detail::throw_if(invalid(marker_opacity, share), "Marker opacity must be between 0 and 1");
        detail::throw_if(marker_every && *marker_every <= 0, "Marker interval must be a positive sample count");
        detail::throw_if(marker_offset && *marker_offset < 0, "Marker offset must be a nonnegative sample index");
    }

    /** Take over the fields that are set in `overrides`. A new fill also fills hollow markers again. */
    constexpr void apply(const style &overrides)
    {
        overrides.validate();
        const auto replace = [](auto &current, const auto &chosen) {
            if (chosen)
            {
                current = chosen;
            }
        };
        replace(color, overrides.color);
        replace(width, overrides.width);
        replace(opacity, overrides.opacity);
        replace(pattern, overrides.pattern);
        replace(marker, overrides.marker);
        replace(marker_size, overrides.marker_size);
        replace(marker_fill, overrides.marker_fill);
        replace(marker_edge, overrides.marker_edge);
        replace(marker_width, overrides.marker_width);
        replace(marker_opacity, overrides.marker_opacity);
        replace(marker_every, overrides.marker_every);
        replace(marker_offset, overrides.marker_offset);
        replace(hollow, overrides.marker_fill ? std::optional(overrides.is_hollow()) : overrides.hollow);
    }
};
} // namespace plots
