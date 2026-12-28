/** @file
 * Configure placement, styling and interaction for pane and matrix legends.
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

namespace detail
{
/// Validate pixel sizes, optionally accepting zero for spacing.
inline float pixels(float value, bool zero = false)
{
    throw_if(!detail::nonnegative(value) || (!zero && value == 0), "Invalid pixel dimension");
    return value;
}
} // namespace detail

/** Appearance and interaction policy for one pane or a shared matrix legend. */
class legend
{
  public:
    /// Compare every setting, for example with a default legend.
    constexpr bool operator==(const legend &) const = default;

    /// Anchor the legend relative to the available drawing rectangle.
    constexpr legend &position(plots::position p) noexcept
    {
        position_ = p;
        return *this;
    }
    /// Arrange legend entries along a row when enabled.
    constexpr legend &horizontal(bool on = true) noexcept
    {
        horizontal_ = on;
        return *this;
    }
    /// Allow legend clicks to toggle dataset visibility.
    constexpr legend &interactive(bool on = true) noexcept
    {
        interactive_ = on;
        return *this;
    }
    /// Highlight the corresponding entry on hover.
    constexpr legend &highlight(bool on = true) noexcept
    {
        highlight_ = on;
        return *this;
    }
    /// Set the background color.
    constexpr legend &background(rgb color) noexcept
    {
        background_ = color;
        return *this;
    }
    /// Set the border color.
    constexpr legend &border(rgb color) noexcept
    {
        border_ = color;
        return *this;
    }
    /// Set the inset between the legend edge and its contents in pixels.
    legend &padding(float px)
    {
        padding_ = detail::pixels(px, true);
        return *this;
    }
    /// Set the gap between legend entries in pixels.
    legend &spacing(float px)
    {
        spacing_ = detail::pixels(px, true);
        return *this;
    }
    /// Set a positive legend text size in pixels.
    legend &size(float px)
    {
        size_ = detail::pixels(px);
        return *this;
    }

    /// Return the legend anchor inside its pane.
    [[nodiscard]] constexpr auto location() const
    {
        return position_;
    }
    /// Check whether legend entries are laid out in a row.
    [[nodiscard]] constexpr bool is_horizontal() const
    {
        return horizontal_;
    }
    /// Check whether legend entries respond to clicks.
    [[nodiscard]] constexpr bool is_interactive() const
    {
        return interactive_;
    }
    /// Check whether hover highlighting is enabled.
    [[nodiscard]] constexpr bool highlights() const
    {
        return highlight_;
    }
    /// Return the configured background color.
    [[nodiscard]] constexpr auto background() const
    {
        return background_;
    }
    /// Return the configured outline color.
    [[nodiscard]] constexpr auto border() const
    {
        return border_;
    }
    /// Return the configured inner padding in pixels.
    [[nodiscard]] constexpr float padding() const
    {
        return padding_;
    }
    /// Return the configured spacing in pixels.
    [[nodiscard]] constexpr float spacing() const
    {
        return spacing_;
    }
    /// Return the configured text height in pixels.
    [[nodiscard]] constexpr auto size() const
    {
        return size_;
    }

  private:
    plots::position position_{plots::position::top_right};
    bool horizontal_{}, interactive_{true}, highlight_{true};
    std::optional<rgb> background_, border_;
    float padding_{5}, spacing_{6};
    std::optional<float> size_;
};
} // namespace plots
