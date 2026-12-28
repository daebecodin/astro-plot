/** @file
 * Store binary data in a text file.
 */
#pragma once

#include "detail/range_views.h"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace plots::plotly
{
/// Encode bytes as base64, the usual way to store binary data in a text file.
inline std::string base64(std::span<const std::byte> bytes)
{
    constexpr std::string_view digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);
    for (const auto start : detail::strided_indices(0, bytes.size(), 3))
    {
        /* Three bytes hold 24 bits, which become four digits of 6 bits. */
        const auto byte = [&](std::size_t i) { return i < bytes.size() ? std::to_integer<unsigned>(bytes[i]) : 0; };
        const unsigned group = byte(start) << 16 | byte(start + 1) << 8 | byte(start + 2);
        for (const int shift : {18, 12, 6, 0})
        {
            text += digits[group >> shift & 0b111111];
        }
    }
    const auto missing = (3 - bytes.size() % 3) % 3;
    return text.replace(text.size() - missing, missing, missing, '=');
}
} // namespace plots::plotly
