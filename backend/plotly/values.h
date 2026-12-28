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
