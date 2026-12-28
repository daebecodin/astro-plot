/** @file
 * The colors of every palette, for both backends.
 */
#pragma once

#include "config/color.h"

#include <array>
#include <span>

namespace plots::detail
{
/**
 * Evenly spaced colors from the lowest value to the highest, written as 0xRRGGBB.
 *
 * Ten of them are built into ImPlot, but Plotly needs their colors too. A test compares both.
 */
namespace stops
{
inline constexpr std::array viridis{0x440154, 0x482475, 0x414487, 0x355f8d, 0x2a788e, 0x21918c, 0x22a884, 0x44bf70,
                                    0x7ad151, 0xbddf26, 0xfde725};
inline constexpr std::array plasma{0x0d0887, 0x41049d, 0x6a00a8, 0x8f0da4, 0xb12a90, 0xcc4778, 0xe16462, 0xf2844b,
                                   0xfca636, 0xfcce25, 0xf0f921};
inline constexpr std::array inferno{0x000004, 0x210c4a, 0x57106e, 0x8a226a, 0xbc3754, 0xdd513a, 0xf98e09, 0xf9cb35,
                                    0xfcffa4};
inline constexpr std::array magma{0x000004, 0x1d1147, 0x51127c, 0x832581, 0xb73779, 0xe65162, 0xfc8961, 0xfec287,
                                  0xfcfdbf};
inline constexpr std::array coolwarm{0x3b4cc0, 0x6282ea, 0x8db0fe, 0xb9d0f9, 0xdddddd, 0xf5c4ad, 0xf49a7b, 0xdd5f4b,
                                     0xb40426};
inline constexpr std::array grayscale{0xffffff, 0x000000};
inline constexpr std::array cividis{0x00224e, 0x1a386f, 0x434e6c, 0x61646f, 0x7d7c78, 0x9b9476, 0xbcae6c, 0xdec958,
                                    0xfee838};
inline constexpr std::array turbo{0x30123b, 0x466be3, 0x28bceb, 0x32f298, 0xa4fc3c, 0xeecf3a, 0xfb7e21, 0xd02f05,
                                  0x7a0403};
inline constexpr std::array spectral{0x9e0142, 0xd53e4f, 0xf46d43, 0xfdae61, 0xfee08b, 0xffffbf, 0xe6f598, 0xabdda4,
                                     0x66c2a5, 0x3288bd, 0x5e4fa2};
inline constexpr std::array rdbu{0x67001f, 0xb2182b, 0xd6604d, 0xf4a582, 0xfddbc7, 0xf7f7f7, 0xd1e5f0, 0x92c5de,
                                 0x4393c3, 0x2166ac, 0x053061};
inline constexpr std::array blues{0xf7fbff, 0xdeebf7, 0xc6dbef, 0x9ecae1, 0x6baed6, 0x4292c6, 0x2171b5, 0x08519c,
                                  0x08306b};
inline constexpr std::array reds{0xfff5f0, 0xfee0d2, 0xfcbba1, 0xfc9272, 0xfb6a4a, 0xef3b2c, 0xcb181d, 0xa50f15,
                                 0x67000d};
inline constexpr std::array greens{0xf7fcf5, 0xe5f5e0, 0xc7e9c0, 0xa1d99b, 0x74c476, 0x41ab5d, 0x238b45, 0x006d2c,
                                   0x00441b};
inline constexpr std::array hot{0x400000, 0x800000, 0xbf0000, 0xff0000, 0xff4000, 0xff8000, 0xffbf00, 0xffff00,
                                0xffff55, 0xffffaa, 0xffffff};
inline constexpr std::array twilight{0xe2d9e2, 0xa6bfca, 0x6d90c0, 0x5f58b0, 0x531e7c, 0x2f1436, 0x64194b, 0x9f3c50,
                                     0xc0755e, 0xd0b39e, 0xe2d9e2};
inline constexpr std::array deep{0x4c72b0, 0xdd8452, 0x55a868, 0xc44e52, 0x8172b3, 0x937860, 0xda8bc3, 0x8c8c8c,
                                 0xccb974, 0x64b5cd};
inline constexpr std::array pastel{0xfbb4ae, 0xb3cde3, 0xccebc5, 0xdecbe4, 0xfed9a6, 0xffffcc, 0xe5d8bd, 0xfddaec,
                                   0xf2f2f2};
inline constexpr std::array paired{0x42cee3, 0x1f78b4, 0xb2df8a, 0x33a02c, 0xfb9a99, 0xe31a1c, 0xfdbf6f, 0xff7f00,
                                   0xcab2d6, 0x6a3d9a, 0xffff99, 0xb15928};
} // namespace stops

/// Read a color that is written as 0xRRGGBB.
constexpr rgb from_hex(int color)
{
    return {color >> 16 & max_channel, color >> 8 & max_channel, color & max_channel};
}

/// Return the colors of a palette from the lowest value to the highest.
constexpr std::span<const int> palette_stops(palette map)
{
    switch (map)
    {
    case palette::viridis:
        return stops::viridis;
    case palette::plasma:
        return stops::plasma;
    case palette::inferno:
        return stops::inferno;
    case palette::magma:
        return stops::magma;
    case palette::coolwarm:
        return stops::coolwarm;
    case palette::grayscale:
        return stops::grayscale;
    case palette::cividis:
        return stops::cividis;
    case palette::turbo:
        return stops::turbo;
    case palette::spectral:
        return stops::spectral;
    case palette::rdbu:
        return stops::rdbu;
    case palette::blues:
        return stops::blues;
    case palette::reds:
        return stops::reds;
    case palette::greens:
        return stops::greens;
    case palette::hot:
        return stops::hot;
    case palette::twilight:
        return stops::twilight;
    case palette::deep:
        return stops::deep;
    case palette::pastel:
        return stops::pastel;
    case palette::paired:
        return stops::paired;
    }
    return stops::viridis;
}

/// Check whether a palette is a list of separate colors, which are never blended.
constexpr bool is_categorical(palette map)
{
    return map == deep || map == pastel || map == paired;
}
} // namespace plots::detail
