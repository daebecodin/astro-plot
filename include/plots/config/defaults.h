/** @file
 * Plotting defaults shared by several files. Change them here and nowhere else.
 *
 * These values have external linkage: the namespace-scope constants are `inline constexpr`, and `static constexpr` members of a named struct are implicitly inline.
 *
 * Proportions used by one drawing routine stay in its own file, for example legend_layout.
 */
#pragma once

#include <array>

namespace plots::detail
{
/**
 * Values the renderer uses for properties a style leaves unset.
 *
 * Lines, markers, legend samples and the style editor all read them, so an unset property looks
 * the same everywhere. Sizes are in pixels.
 */
struct style_defaults
{
    static constexpr float width = 1;
    static constexpr float marker_size = 4; /**< Radius. */
    static constexpr float opacity = 1;
    static constexpr float plane_opacity = .16f; /**< Spatial reference planes stay translucent. */
};

/** Default marker radii in pixels for the smallest and largest value passed to size_by(). */
struct point_radius
{
    static constexpr float small = 2;
    static constexpr float large = 8;
};

/** Default digits. Colorbars show fewer because their labels share a narrow column. */
struct default_digits
{
    static constexpr int axis = 6;
    static constexpr int colorbar = 4;
};

/** Default wall-clock length of one full playback, in seconds, for figures and layouts. */
inline constexpr double playback_seconds = 10;

/** Coordinate names in the order used by every axis index. */
inline constexpr std::array axis_names{"X", "Y", "Z"};

/** Largest value of a color channel stored in one byte. */
inline constexpr int max_channel = 255;

/** Degrees in one turn, for the camera and rotated text. */
inline constexpr int full_turn = 360;
} // namespace plots::detail
