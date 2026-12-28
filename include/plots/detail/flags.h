/** @file
 * Build a bit mask from a list of settings.
 */
#pragma once

#include <initializer_list>

namespace plots::detail
{
/** One bit, or group of bits, and whether to set it. */
struct flag_choice
{
    bool enabled;
    int flag;
};

/**
 * Combine every enabled flag into one mask.
 *
 *     const int flags = combine_flags({{true, ImPlotFlags_NoLegend},
 *                                      {!mouse, ImPlotFlags_NoMouseText},
 *                                      {!zoom, ImPlotFlags_NoBoxSelect}});
 *
 * Each row replaces one `if (setting) { flags |= flag; }`. The rows can be in any order. An empty
 * list, or one with nothing enabled, gives 0. The result is an int because ImGui, ImPlot and
 * ImPlot3D take their flags as int.
 */
constexpr int combine_flags(std::initializer_list<flag_choice> choices) noexcept
{
    int flags = 0;
    for (const auto &[enabled, flag] : choices)
    {
        flags |= enabled ? flag : 0;
    }
    return flags;
}
} // namespace plots::detail
