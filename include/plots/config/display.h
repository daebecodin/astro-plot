/** @file
 * Say who draws, how the window or browser tab looks, and what a saved file contains.
 */
#pragma once

#include "output.h"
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

/** Options for save() of a figure or matrix. The same as plots::output, together with who draws. */
struct save_options
{
    plots::backend backend{default_backend};
    file_name file;
    std::filesystem::path folder{};
    plots::window window{};
    int width{detail::default_picture::width}, height{detail::default_picture::height};
    bool transparent{};
    double fraction{detail::default_picture::fraction};
};
} // namespace plots
