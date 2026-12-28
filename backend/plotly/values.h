/** @file
 * Small pieces used by every part of the Plotly backend.
 */
#pragma once

#include "config/color.h"

#include <format>
#include <initializer_list>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <string_view>

namespace plots::plotly
{
using object = nlohmann::json;

/// Write a color for the browser. The opacity goes into the color, so a line and its markers can differ.
inline std::string css(rgb color, float opacity = 1)
{
    const auto [red, green, blue] = color;
    if (opacity == 1)
    {
        return std::format("#{:02x}{:02x}{:02x}", red, green, blue);
    }
    return std::format("rgba({}, {}, {}, {})", red, green, blue, opacity);
}

/// Write text so that Plotly shows it as it is. It would read "<v>" or "&" as a part of a web page.
inline std::string plain_text(std::string_view text)
{
    std::string result;
    for (const char letter : text)
    {
        switch (letter)
        {
        case '<':
            result += "&lt;";
            break;
        case '>':
            result += "&gt;";
            break;
        case '&':
            result += "&amp;";
            break;
        case '\n':
            result += "<br>";
            break;
        default:
            result += letter;
        }
    }
    return result;
}

struct setting
{
    bool used;
    const char *name;
};

/// Name the first setting the page would lose, instead of drawing a figure without it.
inline void reject_used(std::initializer_list<setting> settings)
{
    for (const auto &[used, name] : settings)
    {
        if (used)
        {
            throw std::invalid_argument(std::format("Not supported by plotly yet: {}", name));
        }
    }
}
} // namespace plots::plotly
