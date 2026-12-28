/** @file
 * Open a page in the browser, or let a browser without a window take a picture of it.
 */
#pragma once

#include "page.h"

#include <filesystem>
#include <string>
#include <string_view>

namespace plots::plotly
{
/** The page writes these lines to its console. The browser reports success even when nothing was drawn. */
struct report
{
    static constexpr std::string_view drawn = "plots: drawn", no_plotly = "plots: no plotly";
};

/// Open a page in the default browser, without waiting for it.
void open_in_browser(const std::filesystem::path &page);

/**
 * Write a picture of the page to the target.
 *
 * A copy of Plotly next to the target is used if there is one, just like for a page. Throws std::runtime_error
 * if no browser is installed or if it could not draw the page.
 */
void take_picture(const std::string &page, const picture &still, const std::filesystem::path &target);
} // namespace plots::plotly
