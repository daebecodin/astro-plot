/** @file
 * Configure session input, playback controls and display defaults.
 */
#pragma once

#include "theme.h"

#include <optional>
#include <string>
#include <tuple>

namespace plots
{
/** Session defaults. No ImGui, ImPlot or SDL types cross this boundary. */
struct config
{
    bool interface{};
    std::optional<bool> playback{}, overlay{};
    bool grid{true}, legend{true}, mouse_coordinates{true}, pan{true}, zoom{true}, rotation{true};
    bool title{true}, labels{true}, ticks{true}, tick_labels{true}, clip{true}, menus{true}, input{true};
    bool canvas{};
    plots::theme theme{plots::theme::dark};
    std::string font{};

    /// Borrow the standalone font path, empty for the built-in font.
    [[nodiscard]] const auto &font_path() const noexcept
    {
        return font;
    }
    /// Resolve a pane override and suppress the grid in canvas mode.
    [[nodiscard]] bool show_grid(std::optional<bool> local) const noexcept
    {
        return !canvas && local.value_or(grid);
    }
    /// Borrow the axis label, tick and canvas visibility settings.
    [[nodiscard]] auto decorations() const noexcept
    {
        return std::tie(labels, ticks, tick_labels, canvas);
    }
    /// Borrow the backend-neutral interaction and decoration flags.
    [[nodiscard]] auto plot_flags() const noexcept
    {
        return std::tie(mouse_coordinates, pan, zoom, rotation, title, clip, menus, input, canvas);
    }

    /// Resolve playback visibility from the explicit override or interface default.
    [[nodiscard]] bool controls() const noexcept
    {
        return playback.value_or(interface);
    }
    /// Resolve point overlay visibility from input and interface settings.
    [[nodiscard]] bool tooltip() const noexcept
    {
        return input && overlay.value_or(interface);
    }
    /// Check whether to display the research interface.
    [[nodiscard]] bool panel() const noexcept
    {
        return interface;
    }
    /// Check whether pointer and keyboard input are enabled.
    [[nodiscard]] bool interactive() const noexcept
    {
        return input;
    }
    /// Check whether pointer input and panning are both enabled.
    [[nodiscard]] bool can_pan() const noexcept
    {
        return input && pan;
    }
    /// Check whether the session permits spatial camera rotation.
    [[nodiscard]] bool can_rotate() const noexcept
    {
        return input && rotation;
    }
    /// Check whether the session permits manual scaling.
    [[nodiscard]] bool can_zoom() const noexcept
    {
        return input && zoom;
    }
    /// Check whether to clip points to the plot rectangle.
    [[nodiscard]] bool clipped() const noexcept
    {
        return clip;
    }
    /// Resolve local and session visibility, including canvas mode.
    [[nodiscard]] bool show_legend(std::optional<bool> local = {}) const noexcept
    {
        return !canvas && local.value_or(legend);
    }
    /// Borrow the session theme for this drawing pass.
    [[nodiscard]] const auto &colors() const noexcept
    {
        return theme;
    }
};
} // namespace plots
