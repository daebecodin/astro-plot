/** @file
 * Choose at run time who draws. Link both plots_gui and plots_plotly to use it.
 *
 *   orbit.show({.backend = plots::backend::implot, .window = controls});
 *   orbit.save({.backend = plots::backend::implot, .file = "orbit", .folder = "output"});
 *
 * When the backend is known while writing the program, name it instead: plots::implot::show(orbit, controls).
 */
#pragma once

#include "implot.h"
#include "plotly.h"

namespace plots::detail
{
/**
 * An ImPlot window blocks until it is closed. A page opens in the browser and the call returns right away.
 * Both throw std::invalid_argument when the backend cannot draw the figure, so a program can offer the other.
 */
template <class Plot> void displayable<Plot>::show(const display &options) const
{
    switch (options.backend)
    {
    case backend::implot:
        return implot::show(plot(), options.window);
    case backend::plotly:
        return plotly::show(plot(), options.window);
    }
    throw std::invalid_argument("Unknown backend");
}

template <class Plot> void displayable<Plot>::save(const save_options &options) const
{
    const output file{.file = options.file,
                      .folder = options.folder,
                      .window = options.window,
                      .width = options.width,
                      .height = options.height,
                      .transparent = options.transparent,
                      .fraction = options.fraction};
    switch (options.backend)
    {
    case backend::implot:
        return implot::save(plot(), file);
    case backend::plotly:
        return plotly::save(plot(), file);
    }
    throw std::invalid_argument("Unknown backend");
}
} // namespace plots::detail
