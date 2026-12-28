/** @file
 * Say who draws, how the window or browser tab looks, and what a saved file contains.
 */
#pragma once

#include "window.h"

namespace plots
{
enum class backend
{
    implot, /**< A window. */
    plotly  /**< A page in the browser. */
};

/** Who draws when a program does not say. show() and save() of figures and matrices both use it. */
inline constexpr backend default_backend = backend::plotly;

/**
 * Options for show(). A program can keep one and change the backend while it runs:
 *
 *   plots::display options{.window = {.toolbar = true}};
 *   orbit.show(options);
 *   options.backend = plots::backend::implot;
 *   orbit.show(options);
 */
struct display
{
    plots::backend backend{default_backend};
    plots::window window{};
};

/** Options for save(). Plotly writes a page and ImPlot a PNG file. */
struct save_options
{
    plots::backend backend{default_backend};
    plots::window window{};
    int width{1600}, height{1000}; /**< In pixels. This and the rest are only for PNG files. */
    bool transparent{};
    double fraction{1}; /**< Which moment of an animation, from 0 to 1. */
};
} // namespace plots
