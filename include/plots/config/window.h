/** @file
 * Choose what the window or browser tab around the plots offers, and how it looks.
 */
#pragma once

#include "theme.h"

#include <string>

namespace plots
{
/**
 * Settings of the window or browser tab. Both backends read them.
 *
 * By default there is only the plot: everything visible is off until you ask for it. The object knows
 * nothing about the data, so one can serve every plot of a program:
 *
 *   const plots::window controls{.playback = true, .hover = true};
 *   orbit.show(controls);
 *   orbit.show({.backend = plots::backend::implot, .window = controls});
 *
 * What a plot should keep in any window belongs to the figure instead, such as grid(false).
 */
struct window
{
    bool zoom{true}, pan{true}, rotate{true}; /**< What the mouse can do. Only 3D plots rotate. */
    bool playback{};                          /**< The play button and time slider of an animated plot. */
    bool toolbar{};                           /**< Settings, reset and a right-click menu, or Plotly's toolbar. */
    bool hover{};                             /**< The values next to the mouse. */
    bool input{true};                         /**< Turn it off to ignore the mouse and the keyboard. */
    plots::theme theme{plots::theme::dark};
    std::string font{}; /**< The path to a font file. Without one, each backend uses its own font. */

    /// Check whether the mouse can change the scale.
    [[nodiscard]] bool can_zoom() const noexcept
    {
        return input && zoom;
    }
    /// Check whether the mouse can move the view.
    [[nodiscard]] bool can_pan() const noexcept
    {
        return input && pan;
    }
    /// Check whether the mouse and the keyboard can turn a 3D plot.
    [[nodiscard]] bool can_rotate() const noexcept
    {
        return input && rotate;
    }
    /// Check whether to show the values next to the mouse.
    [[nodiscard]] bool can_hover() const noexcept
    {
        return input && hover;
    }
};
} // namespace plots
