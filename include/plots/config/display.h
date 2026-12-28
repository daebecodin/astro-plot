/** @file
 * Say who draws and how the window or browser tab looks.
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

/**
 * Options for show(). Every program can keep one and change the backend while it runs:
 *
 *   plots::display options{.window = {.toolbar = true}};
 *   orbit.show(options);
 *   options.backend = plots::backend::plotly;
 *   orbit.show(options);
 */
struct display
{
    plots::backend backend{plots::backend::implot};
    plots::window window{};
};
} // namespace plots
