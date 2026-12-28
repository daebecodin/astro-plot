/** @file
 * Define the plotting color cycle, surface colors and default dimensions.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "color.h"

#include <array>
#include <cstddef>
#include <tuple>

namespace plots
{
/** Copy a preset and override only the desired properties. Dimensions are in pixels. */
struct theme
{
    rgb window{19, 21, 26}, frame{28, 31, 38}, plot{20, 23, 29}, border{73, 80, 93};
    rgb grid{52, 58, 69}, axis{179, 187, 201}, ticks{135, 146, 165}, title{242, 245, 250};
    rgb text{224, 229, 237}, legend{32, 36, 44}, legend_border{76, 84, 98}, tooltip{36, 40, 49};
    rgb accent{96, 171, 240}, selection{255, 198, 86}, button{54, 81, 110};
    std::array<rgb, 8> cycle{{{105, 180, 255},
                              {255, 168, 90},
                              {94, 210, 161},
                              {239, 120, 145},
                              {182, 152, 255},
                              {242, 210, 105},
                              {95, 221, 231},
                              {240, 152, 218}}};
    float padding{8}, spacing{6}, thickness{1}, rounding{3};
    static const theme dark;
    /// Return the surrounding canvas color.
    [[nodiscard]] auto window_color() const noexcept
    {
        return window;
    }
    /// Borrow the legend fill and outline colors.
    [[nodiscard]] auto legend_colors() const noexcept
    {
        return std::tie(legend, legend_border);
    }
    /// Borrow the default sequence for unstyled datasets.
    [[nodiscard]] const auto &series_colors() const noexcept
    {
        return cycle;
    }
    /// Return the default color of a dataset by its position. The colors repeat after the last one.
    [[nodiscard]] constexpr rgb series_color(std::size_t index) const noexcept
    {
        return cycle[index % cycle.size()];
    }
    /// Require finite nonnegative spacing, thickness and rounding.
    void validate() const
    {
        for (float value : {padding, spacing, thickness, rounding})
        {
            detail::throw_if(!detail::nonnegative(value), "Expected nonnegative finite theme dimensions");
        }
    }
};
inline constexpr theme theme::dark{};
} // namespace plots
