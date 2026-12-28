/** @file
 * Show figures with ImPlot in a window and save them as PNG files.
 */
#pragma once

#include "figure.h"

namespace plots
{
/**
 * The backend that draws in a window. plots::plotly has the same show() and save(), called in the same way:
 *
 *   namespace plt = plots::implot;
 *   plt::show(orbit, controls);
 *   plt::save(orbit, {.file = "orbit", .folder = "output", .window = controls});
 */
namespace implot
{
/** Open an SDL window and wait until it is closed. Call on the main thread. */
void show(const matrix &layout, const window &settings = {});

/** Write a PNG file without opening a window, or a Plotly page if the name ends in .html. */
void save(const matrix &layout, const output &options);

/* The same for one figure, which is a matrix with one cell. */

inline void show(const figure &fig, const window &settings = {})
{
    implot::show(matrix(1, 1, {fig}), settings);
}
inline void save(const figure &fig, const output &options)
{
    implot::save(matrix(1, 1, {fig}), options);
}
} // namespace implot
} // namespace plots
