/** @file
 * Set annotation typography, rotation, colors and leader geometry.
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
/** Reusable annotation appearance. Unset text color and size follow the host theme. */
class text_style
{
  public:
    /// Set the label foreground color.
    constexpr text_style &color(rgb value) noexcept
    {
        color_ = value;
        return *this;
    }
    /// Set the background color.
    constexpr text_style &background(rgb value) noexcept
    {
        background_ = value;
        return *this;
    }
    /// Set the border color.
    constexpr text_style &border(rgb value) noexcept
    {
        border_ = value;
        return *this;
    }
    /// Draw a leader pointing to the annotation anchor.
    constexpr text_style &arrow(bool enabled = true) noexcept
    {
        arrow_ = enabled;
        return *this;
    }

    /// Set a positive text height in pixels.
    constexpr text_style &size(float pixels)
    {
        detail::throw_if(!detail::positive(pixels), "Expected a finite positive text size");
        size_ = pixels;
        return *this;
    }

    /** Counterclockwise text rotation in screen space, in degrees. */
    constexpr text_style &angle(float degrees)
    {
        detail::throw_if(!std::isfinite(degrees), "Expected a finite angle");
        angle_ = degrees;
        return *this;
    }

    /// Return the counterclockwise text angle in degrees.
    [[nodiscard]] constexpr float angle() const noexcept
    {
        return angle_;
    }

    /** Offset from anchor to nearest label edge, in pixels. Positive y points down. */
    constexpr text_style &offset(float dx, float dy)
    {
        detail::throw_if(!std::isfinite(dx) || !std::isfinite(dy), "Expected finite annotation offsets");
        offset_ = {dx, dy};
        return *this;
    }

    /** Apply the same opacity to text, arrow, background and border. */
    constexpr text_style &opacity(float value)
    {
        detail::throw_if(!detail::unit_interval(value), "Expected text opacity between 0 and 1");
        opacity_ = value;
        return *this;
    }

    /// Return the configured color.
    [[nodiscard]] constexpr auto color() const noexcept
    {
        return color_;
    }
    /// Return the configured background color.
    [[nodiscard]] constexpr auto background() const noexcept
    {
        return background_;
    }
    /// Return the configured outline color.
    [[nodiscard]] constexpr auto border() const noexcept
    {
        return border_;
    }
    /// Return the configured text height in pixels.
    [[nodiscard]] constexpr auto size() const noexcept
    {
        return size_;
    }
    /// Return the horizontal and vertical displacement in screen pixels.
    [[nodiscard]] constexpr auto offset() const noexcept
    {
        return offset_;
    }
    /// Return the configured opacity.
    [[nodiscard]] constexpr float opacity() const noexcept
    {
        return opacity_;
    }
    /// Check whether the annotation includes a leader arrow.
    [[nodiscard]] constexpr bool has_arrow() const noexcept
    {
        return arrow_;
    }

  private:
    std::optional<rgb> color_, background_, border_;
    std::optional<float> size_;
    std::array<float, 2> offset_{10, -10};
    float opacity_{1}, angle_{};
    bool arrow_{};
};
} // namespace plots
