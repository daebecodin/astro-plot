/** @file
 * Select a fixed stroke pattern with spacing measured in display pixels.
 */
#pragma once

namespace plots
{
/** Stroke presets. Dash lengths are measured in screen pixels. */
enum class pattern
{
    none,
    solid,
    dashed,
    dotted,
    dashdot,
    dashdotdot,
    short_dash,
    long_dash,
    dense_dash,
    dense_dot,
    loose_dash,
    loose_dot
};
} // namespace plots
