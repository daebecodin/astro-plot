/** @file
 * Specify checked RGB channels and named scalar color palettes.
 */
#pragma once

#include "../detail/throw_if.h"
#include "defaults.h"

#include <array>
#include <cstdint>

namespace plots
{
/** Opaque sRGB channels, each in [0, 255]. */
struct rgb
{
    /// Construct a color from three checked byte channels.
    constexpr rgb(int r, int g, int b) : red(channel(r)), green(channel(g)), blue(channel(b))
    {
    }
    /// Compare all three RGB channels.
    constexpr bool operator==(const rgb &) const = default;

    std::uint8_t red, green, blue;

  private:
    /// Reject channel values outside the inclusive range 0 through 255.
    static constexpr std::uint8_t channel(int value)
    {
        detail::throw_if(value < 0 || value > detail::max_channel, "RGB channels must be between 0 and 255");
        return static_cast<std::uint8_t>(value);
    }
};

inline constexpr rgb red{255, 0, 0}, green{0, 255, 0}, blue{0, 0, 255};
inline constexpr rgb white{255, 255, 255}, black{0, 0, 0}, orange{255, 165, 0};
inline constexpr rgb yellow{255, 255, 0}, cyan{0, 255, 255}, magenta{255, 0, 255};

inline constexpr rgb gray{128, 128, 128};

enum class palette
{
    viridis,
    plasma,
    inferno,
    magma,
    coolwarm,
    grayscale,
    cividis,
    turbo,
    spectral,
    rdbu,
    blues,
    reds,
    greens,
    hot,
    twilight,
    deep,
    pastel,
    paired
};
inline constexpr std::array palette_names{"Viridis", "Plasma", "Inferno",  "Magma", "Coolwarm", "Grayscale",
                                          "Cividis", "Turbo",  "Spectral", "RdBu",  "Blues",    "Reds",
                                          "Greens",  "Hot",    "Twilight", "Deep",  "Pastel",   "Paired"};
using enum palette;
} // namespace plots
