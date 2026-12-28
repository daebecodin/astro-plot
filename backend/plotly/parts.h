/** @file
 * The parts of a Plotly figure.
 */
#pragma once

#include "figure.h"
#include "values.h"

#include <cmath>
#include <cstddef>

namespace plots::plotly
{
/// Describe every line, set of points and vector field. Plotly calls them traces.
object traces(const figure &fig);

/// Add the traces of one vector field.
void add_arrows(object &result, const figure &fig, std::size_t index);

/// Describe everything around the data: title, axes, colors and legend.
object layout(const figure &fig);

/// Convert a position on an axis or color scale. On a log scale, Plotly wants powers of ten: 2 instead of 100.
inline double place(double value, bool logarithmic)
{
    return logarithmic ? std::log10(value) : value;
}

/// Convert both ends of a range in the same way.
inline limits place(limits range, bool logarithmic)
{
    const auto [lower, upper] = range;
    return {place(lower, logarithmic), place(upper, logarithmic)};
}
} // namespace plots::plotly
