/** @file
 * Choose at run time who draws. Link both plots_gui and plots_plotly to use it.
 */
#pragma once

#include "implot.h"
#include "plotly.h"

namespace plots
{
/**
 * Open the figures with the chosen backend.
 *
 *   plots::show(layout, {.backend = plots::backend::plotly, .window = controls});
 *
 * An ImPlot window blocks until it is closed. A page opens in the browser and the call returns right away.
 * Both throw std::invalid_argument when the backend cannot draw the figure, so a program can offer the other.
 */
inline void show(const matrix &layout, const display &options)
{
    switch (options.backend)
    {
    case backend::implot:
        return implot::show(layout, options.window);
    case backend::plotly:
        return plotly::show(layout, options.window);
    }
    throw std::invalid_argument("Unknown backend");
}

/// Open one figure with the chosen backend.
inline void show(const figure &fig, const display &options)
{
    show(matrix(1, 1, {fig}), options);
}

/* Defined here because it needs both backends. */
template <class Plot>
template <class Self>
void detail::displayable<Plot>::show(this Self &&self, const display &options)
{
    plots::show(as_plot(std::forward<Self>(self)), options);
}
} // namespace plots
