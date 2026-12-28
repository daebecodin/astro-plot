/** @file
 * Choose at run time who draws. Link both plots_gui and plots_plotly to use it.
 *
 *   orbit.show({.backend = plots::backend::implot, .window = controls});
 *   orbit.save("orbit", "output", {.backend = plots::backend::implot});
 *
 * When the backend is known while writing the program, name it instead: plots::implot::show(orbit, controls).
 */
#pragma once

#include "implot.h"
#include "plotly.h"

namespace plots::detail
{
/// Check whether the options ask for something that only a PNG file has.
[[nodiscard]] inline bool describes_image(const save_options &options)
{
    const save_options normal;
    return options.width != normal.width || options.height != normal.height ||
           options.transparent != normal.transparent || options.fraction != normal.fraction;
}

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

template <class Plot>
void displayable<Plot>::save(const std::filesystem::path &name, const std::filesystem::path &directory,
                             const save_options &options) const
{
    switch (options.backend)
    {
    case backend::implot:
        return implot::save(plot(), name, directory,
                            {.window = options.window,
                             .width = options.width,
                             .height = options.height,
                             .transparent = options.transparent,
                             .fraction = options.fraction});
    case backend::plotly:
        throw_if(name.extension() != ".png" && describes_image(options),
                 "Width, height, transparent and fraction are only for PNG files. "
                 "Use {.backend = plots::backend::implot}");
        return plotly::save(plot(), name, directory, {.window = options.window});
    }
    throw std::invalid_argument("Unknown backend");
}
} // namespace plots::detail
