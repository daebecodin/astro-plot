/** @file
 * Draw figures with Plotly, as data for another program or as a page for the browser.
 */
#pragma once

#include "figure.h"

#include <filesystem>
#include <string>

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
 * Return the figure as the text of a JSON object with Plotly's `data`, `layout` and `config`.
 *
 * For an animated figure they show the end of the recording. The object then also has a `playback` with
 * the clock, which only the script in our page understands. The page also adds the player, the font file
 * and the effect of `input` from the window settings.
 */
[[nodiscard]] std::string json(const figure &fig, const window &settings = {});

/// Return a complete page that draws the figure in a browser.
[[nodiscard]] std::string html(const figure &fig, const window &settings = {});

/** Write the page to a file. The filename is relative to the supplied directory. */
void save(const figure &fig, std::filesystem::path name, const std::filesystem::path &directory,
          const window &settings = {});

/** Write the page to the temporary folder and open it in the browser. Returns without waiting for it. */
void show(const figure &fig, const window &settings = {});
} // namespace plots::plotly
