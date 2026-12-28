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
 *   plots::show(layout, {.backend = plots::backend::implot, .window = controls});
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

namespace detail
{
/// Check whether the options ask for something that only a PNG file has.
[[nodiscard]] inline bool describes_image(const save_options &options)
{
    const save_options normal;
    return options.width != normal.width || options.height != normal.height ||
           options.transparent != normal.transparent || options.fraction != normal.fraction;
}
} // namespace detail

/**
 * Write the figures to a file with the chosen backend. The filename is relative to the directory.
 *
 *   plots::save(orbit, "orbit", "output");                                         output/orbit.html
 *   plots::save(orbit, "orbit", "output", {.backend = plots::backend::implot});    output/orbit.png
 */
inline void save(const matrix &layout, const std::filesystem::path &name, const std::filesystem::path &directory,
                 const save_options &options = {})
{
    switch (options.backend)
    {
    case backend::implot:
        return implot::save(layout, name, directory,
                            {.width = options.width,
                             .height = options.height,
                             .transparent = options.transparent,
                             .fraction = options.fraction,
                             .settings = options.window});
    case backend::plotly:
        detail::throw_if(name.extension() != ".png" && detail::describes_image(options),
                         "Width, height, transparent and fraction are only for PNG files. "
                         "Use {.backend = plots::backend::implot}");
        return plotly::save(layout, name, directory, options.window);
    }
    throw std::invalid_argument("Unknown backend");
}

/// Write one figure to a file with the chosen backend.
inline void save(const figure &fig, const std::filesystem::path &name, const std::filesystem::path &directory,
                 const save_options &options = {})
{
    plots::save(matrix(1, 1, {fig}), name, directory, options);
}

template <class Plot> void detail::displayable<Plot>::show(const display &options) const
{
    plots::show(plot(), options);
}

template <class Plot>
void detail::displayable<Plot>::save(const std::filesystem::path &name, const std::filesystem::path &directory,
                                     const save_options &options) const
{
    plots::save(plot(), name, directory, options);
}
} // namespace plots
