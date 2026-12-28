/** @file
 * Translate RGB colors, scalar palettes and marker styles to native drawing specifications.
 */
#pragma once

#include "backend/appearance.h"
#include "backend/palettes.h"
#include "figure.h"
#include "markers.h"
#include <imgui.h>
#include <implot.h>
#include <implot3d.h>
#include <algorithm>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace plots::detail
{
/** Scale a byte channel to the range [0, 1] used by ImGui. */
constexpr float channel_fraction(int byte) noexcept
{
    return byte / float{max_channel};
}

/** Round a fraction to the nearest byte channel, clamping values outside [0, 1]. */
constexpr int channel_byte(float fraction) noexcept
{
    return static_cast<int>(std::clamp(fraction, 0.f, 1.f) * max_channel + .5f);
}

/// Convert byte RGB channels to an opaque normalized ImGui color.
inline ImVec4 rgba(rgb color)
{
    const auto [r, g, b] = color;
    return {channel_fraction(r), channel_fraction(g), channel_fraction(b), 1.f};
}

/**
 * Pack byte RGB channels into the 32-bit color used by ImGui draw lists.
 * The result is opaque. Use with_alpha() to apply an item's opacity afterward.
 */
inline ImU32 packed(rgb color)
{
    return ImGui::ColorConvertFloat4ToU32(rgba(color));
}

/** Register continuous ramps once per ImPlot context. Both renderers use this sampler. */
inline ImPlotColormap ramp(const char *name, palette map)
{
    const auto existing = ImPlot::GetColormapIndex(name);
    if (existing >= 0)
    {
        return existing;
    }
    std::vector<ImVec4> colors;
    for (const int color : palette_stops(map))
    {
        colors.push_back(rgba(from_hex(color)));
    }
    return ImPlot::AddColormap(name, colors.data(), static_cast<int>(colors.size()), false);
}

/// Resolve a palette in the active ImPlot context.
inline ImPlotColormap colormap_id(palette map)
{
    switch (map)
    {
    case viridis:
        return ImPlotColormap_Viridis;
    case plasma:
        return ImPlotColormap_Plasma;
    case grayscale:
        return ImPlotColormap_Greys;
    case spectral:
        return ImPlotColormap_Spectral;
    case rdbu:
        return ImPlotColormap_RdBu;
    case hot:
        return ImPlotColormap_Hot;
    case twilight:
        return ImPlotColormap_Twilight;
    case deep:
        return ImPlotColormap_Deep;
    case pastel:
        return ImPlotColormap_Pastel;
    case paired:
        return ImPlotColormap_Paired;
    case cividis:
        return ramp("plots.cividis", map);
    case turbo:
        return ramp("plots.turbo", map);
    case blues:
        return ramp("plots.blues", map);
    case reds:
        return ramp("plots.reds", map);
    case greens:
        return ramp("plots.greens", map);
    case inferno:
        return ramp("plots.inferno", map);
    case magma:
        return ramp("plots.magma", map);
    case coolwarm:
        return ramp("plots.coolwarm", map);
    }
    return ImPlotColormap_Viridis;
}

/// Resolve a palette and direction in the active ImPlot context.
inline ImPlotColormap colormap_id(palette map, bool reverse)
{
    const auto id = colormap_id(map);
    if (!reverse)
    {
        return id;
    }
    static const auto reversed = [] {
        std::array<std::string, palette_names.size()> names;
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            names[i] = std::string("plots.") + palette_names[i] + "_r";
        }
        return names;
    }();
    const auto &name = reversed.at(std::to_underlying(map));
    const auto existing = ImPlot::GetColormapIndex(name.c_str());
    if (existing >= 0)
    {
        return existing;
    }
    const int count = ImPlot::GetColormapSize(id);
    std::vector<ImVec4> colors;
    colors.reserve(count);
    for (int i = count; i > 0; --i)
    {
        colors.push_back(ImPlot::GetColormapColor(i - 1, id));
    }
    return ImPlot::AddColormap(name.c_str(), colors.data(), count, is_categorical(map));
}

/** Combine the item's opacity with one sample's override. An empty channel changes nothing. */
inline float sample_alpha(float item, std::span<const float> overrides, std::size_t index)
{
    return overrides.empty() ? item : item * overrides[index];
}

/// Read an item's automatic color from the active backend's series cycle.
inline ImVec4 cycle_color(bool spatial, int index)
{
    return spatial ? ImPlot3D::GetColormapColor(index) : ImPlot::GetColormapColor(index);
}

/// Resolve the active item color for a stroke or marker.
inline ImVec4 item_color(const style &appearance, bool spatial, int index, bool points)
{
    auto color = appearance.color() ? rgba(*appearance.color()) : cycle_color(spatial, index);
    color.w = points ? marker_alpha(appearance) : line_alpha(appearance);
    return color;
}

/// Apply opacity to a packed renderer color.
inline ImU32 with_alpha(ImU32 color, float opacity)
{
    const auto alpha = static_cast<ImU32>(channel_byte(opacity));
    return (color & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT);
}

/// Apply the selected stroke or marker tint to a native color.
inline ImVec4 tint(std::optional<rgb> value, ImVec4 fallback)
{
    if (!value)
    {
        return fallback;
    }
    auto color = rgba(*value);
    color.w = fallback.w;
    return color;
}

/// Translate appearance and optional per-point colors into a native item specification.
template <class Spec> Spec specification(const style &appearance, ImU32 *colors, bool points, int index)
{
    constexpr bool spatial = std::same_as<Spec, ImPlot3DSpec>;
    Spec spec;
    const auto base = item_color(appearance, spatial, index, points);
    spec.LineColor = base;
    spec.LineWeight = line_width(appearance);
    if (!points)
    {
        spec.LineColors = colors;
        spec.Marker = marker_id(marker::none, spatial);
        return spec;
    }

    spec.Marker = marker_id(appearance.marker().value_or(marker::circle), spatial);
    spec.MarkerSize = marker_radius(appearance);
    spec.LineWeight = appearance.marker_width().value_or(spec.LineWeight);
    spec.MarkerLineColor = tint(appearance.marker_edge(), base);
    spec.MarkerFillColor = tint(appearance.marker_fill(), base);
    spec.FillColor = spec.MarkerFillColor;
    spec.FillAlpha = appearance.is_hollow() ? 0.f : 1.f;
    if (!appearance.marker_edge())
    {
        spec.MarkerLineColors = colors;
    }
    if (!appearance.marker_fill() && !appearance.is_hollow())
    {
        spec.MarkerFillColors = colors;
    }
    return spec;
}
} // namespace plots::detail
