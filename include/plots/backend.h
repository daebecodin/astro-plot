/** @file
 * Choose at run time who draws. Link both plots_gui and plots_plotly to use it.
 */
#pragma once

#include "implot.h"
#include "plotly.h"

namespace plots
{
enum class backend
{
    implot, /**< A window. */
    plotly  /**< A page in the browser. */
};

/**
 * Open the figures with the chosen backend.
 *
 * An ImPlot window blocks until it is closed. A page opens in the browser and the call returns right away.
 * Both throw std::invalid_argument when the backend cannot draw the figure, so a program can offer the other.
 */
inline void show(const matrix &layout, backend choice, const window &settings = {})
{
    switch (choice)
    {
    case backend::implot:
        return implot::show(layout, settings);
    case backend::plotly:
        return plotly::show(layout, settings);
    }
    throw std::invalid_argument("Unknown backend");
}

/// Open one figure with the chosen backend.
inline void show(const figure &fig, backend choice, const window &settings = {})
{
    show(matrix(1, 1, {fig}), choice, settings);
}
} // namespace plots
