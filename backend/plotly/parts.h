/** @file
 * The two halves of a Plotly figure.
 */
#pragma once

#include "figure.h"
#include "values.h"

namespace plots::plotly
{
/// Describe every line and set of points. Plotly calls them traces.
object traces(const figure &fig);

/// Describe everything around the data: title, axes, colors and legend.
object layout(const figure &fig);
} // namespace plots::plotly
