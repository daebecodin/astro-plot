/** @file
 * Draw figures with Plotly, as data for another program or as a page for the browser.
 */
#pragma once

#include "figure.h"

#include <filesystem>
#include <string>
#include <utility>

/**
 * Each function builds on the one before: json() is the data, html() puts it in a page, save() writes
 * the page to a file, and show() opens it.
 *
 * All of them throw std::invalid_argument when the figure uses something this backend cannot draw yet.
 * The message names it, so nothing goes missing silently.
 */
namespace plots::plotly
{
/**
 * Return the figures as the text of a JSON object with Plotly's `data`, `layout` and `config`.
 *
 * For animated figures they show the end of the recording. The object then also has a `playback` with
 * the clocks, which only the script in our page understands. The page also adds the play button, the font file
 * and the effect of `input` from the window settings.
 */
[[nodiscard]] std::string json(const matrix &layout, const window &settings = {});

/// Return a complete page that draws the figures in a browser.
[[nodiscard]] std::string html(const matrix &layout, const window &settings = {});

struct save_options
{
    plots::window window{};
};

/** Write the page to a file. The filename is relative to the supplied directory. */
void save(const matrix &layout, std::filesystem::path name, const std::filesystem::path &directory,
          const save_options &options = {});

/** Write the page to the temporary folder and open it in the browser. Returns without waiting for it. */
void show(const matrix &layout, const window &settings = {});

/* The same for one figure, which is a matrix with one cell. */

[[nodiscard]] inline std::string json(const figure &fig, const window &settings = {})
{
    return plotly::json(matrix(1, 1, {fig}), settings);
}
[[nodiscard]] inline std::string html(const figure &fig, const window &settings = {})
{
    return plotly::html(matrix(1, 1, {fig}), settings);
}
inline void save(const figure &fig, std::filesystem::path name, const std::filesystem::path &directory,
                 const save_options &options = {})
{
    plotly::save(matrix(1, 1, {fig}), std::move(name), directory, options);
}
inline void show(const figure &fig, const window &settings = {})
{
    plotly::show(matrix(1, 1, {fig}), settings);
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
