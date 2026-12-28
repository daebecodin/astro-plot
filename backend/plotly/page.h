/** @file
 * Turn figures into Plotly's data and a web page. Only the backend and its tests use these functions.
 */
#pragma once

#include "figure.h"

#include <filesystem>
#include <optional>
#include <string>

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

/** A page that holds still, so that a browser can take a picture of it. */
struct picture
{
    int width, height;
    bool transparent;
    double fraction;
};

/// Return a complete page that draws the figures in a browser.
[[nodiscard]] std::string html(const matrix &layout, const window &settings = {},
                               const std::optional<picture> &still = {});

/// Read a whole file. The result is empty if there is none.
[[nodiscard]] std::string read(const std::filesystem::path &path);

/// Write the text of a page to a file.
void write(const std::filesystem::path &path, const std::string &page);
} // namespace plots::plotly
