/** @file
 * Say where a saved plot goes and what the picture looks like.
 */
#pragma once

#include "window.h"

#include <filesystem>
#include <string>
#include <utility>

namespace plots
{
/** The name of a file. It has no default, so save() without one does not compile. */
struct file_name
{
    std::filesystem::path path;

    file_name(const char *name) : path(name)
    {
    }
    file_name(std::string name) : path(std::move(name))
    {
    }
    file_name(std::filesystem::path name) : path(std::move(name))
    {
    }
};

namespace detail
{
/** The picture when a program does not say. Pages have no size, so asking for another one is an error there. */
struct default_picture
{
    static constexpr int width = 1600, height = 1000;
    static constexpr double fraction = 1;
};
} // namespace detail

/**
 * What to save, for plots::plotly::save() and plots::implot::save().
 *
 *   plots::plotly::save(orbit, {.file = "orbit", .folder = "output"});    output/orbit.png
 *
 * Without an ending, the file is a PNG picture. A name that ends in .html gives a page for the browser.
 * Plotly draws every page, whichever backend was chosen.
 */
struct output
{
    file_name file;
    std::filesystem::path folder{}; /**< Created if it is missing. Empty is the current folder. */
    plots::window window{};
    int width{detail::default_picture::width}, height{detail::default_picture::height}; /**< In pixels. */
    bool transparent{};
    double fraction{detail::default_picture::fraction}; /**< Which moment of an animation, from 0 to 1. */
};
} // namespace plots
