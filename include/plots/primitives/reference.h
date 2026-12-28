/** @file
 * Reference lines and planes at a fixed coordinate.
 */
#pragma once

#include "../config/style.h"

#include <cstddef>
#include <optional>
#include <string>

namespace plots
{
/** A line across the plot, for hline() and vline(). */
struct reference
{
    std::optional<double> at{}; /**< The coordinate, in the units of the axis. */
    std::string label{};
    plots::style style{};
    bool in_legend{}; /**< Needs a label. */
};

/** A plane through a 3D plot, for xyplane(), xzplane() and yzplane(). */
struct plane
{
    std::optional<double> at{}; /**< The coordinate, in the units of the axis. */
    plots::style style{};
};

namespace detail
{
/** A checked line or plane, as a figure stores it. */
struct guide
{
    std::size_t axis;
    double value;
    std::string label;
    plots::style appearance;
    bool in_legend{};
};
} // namespace detail
} // namespace plots
