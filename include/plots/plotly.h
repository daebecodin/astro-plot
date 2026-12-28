/** @file
 * Show figures with Plotly in the browser and save them as PNG files or pages.
 */
#pragma once

#include "figure.h"

/**
 * The backend that draws in the browser. plots::implot has the same show() and save(), called in the same way:
 *
 *   namespace plt = plots::plotly;
 *   plt::show(orbit, controls);
 *   plt::save(orbit, {.file = "orbit", .folder = "output", .window = controls});
 *
 * Both throw std::invalid_argument when the figure uses something this backend cannot draw yet.
 * The message names it, so nothing goes missing silently.
 */
namespace plots::plotly
{
/** Open a page in the browser. Returns without waiting for it. */
void show(const matrix &layout, const window &settings = {});

/**
 * Write a PNG file, or a page if the name ends in .html.
 *
 * Chrome, Edge or Chromium takes the picture without opening a window. Set the environment variable
 * PLOTS_BROWSER to use one that is installed somewhere else.
 */
void save(const matrix &layout, const output &options);

/* The same for one figure, which is a matrix with one cell. */

inline void show(const figure &fig, const window &settings = {})
{
    plotly::show(matrix(1, 1, {fig}), settings);
}
inline void save(const figure &fig, const output &options)
{
    plotly::save(matrix(1, 1, {fig}), options);
}
} // namespace plots::plotly

namespace plots
{
static_assert(default_backend == backend::plotly, "show() below opens the default backend");

template <class Plot> void detail::displayable<Plot>::show(const window &settings) const
{
    plotly::show(plot(), settings);
}
} // namespace plots
