/** @file
 * Put a figure in a web page, save the page and open it in the browser.
 */
#include "backend/output_name.h"
#include "config/theme.h"
#include "player.h"
#include "plots/plotly.h"
#include "schema.h"
#include "values.h"

#include <atomic>
#include <format>
#include <fstream>
#include <spawn.h>
#include <stdexcept>
#include <string_view>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>
#include <utility>

extern char **environ;

namespace plots::plotly
{
namespace
{
#ifdef __APPLE__
constexpr auto opener = "open";
#else
constexpr auto opener = "xdg-open";
#endif

/// Hide every `<`, because a series named "</script>" would end the script early.
std::string escape_tags(std::string text)
{
    constexpr std::string_view escaped = "\\u003c"; /* Means `<` inside a JSON string. */
    for (auto at = text.find('<'); at != std::string::npos; at = text.find('<', at + escaped.size()))
    {
        text.replace(at, 1, escaped);
    }
    return text;
}

/// Put the controls below the plot, in the colors of the theme.
std::string player_style()
{
    const auto &colors = theme::dark;
    return std::format("body {{ display: flex; flex-direction: column; height: 100vh; background: {}; color: {};"
                       " font: 14px sans-serif }}\n"
                       "#plot {{ flex: 1; min-height: 0 }}\n"
                       "#controls {{ display: flex; gap: 12px; align-items: center; padding: 8px 16px }}\n"
                       "#slider {{ flex: 1; accent-color: {} }}\n"
                       "#clock {{ min-width: 12em; font-variant-numeric: tabular-nums }}",
                       css(colors.frame), css(colors.text), css(colors.accent));
}

void write(const std::filesystem::path &path, const std::string &page)
{
    std::ofstream file(path, std::ios::binary);
    file << page << std::flush;
    if (!file)
    {
        throw std::runtime_error("Saving the page failed: " + path.string());
    }
}

/// Name a page after this process and a counter, so that two plots never replace each other.
std::filesystem::path temporary_page()
{
    static std::atomic<unsigned> count{};
    return std::filesystem::temp_directory_path() / std::format("plot-{}-{}.html", getpid(), ++count);
}

/**
 * Start the program that opens files in the browser.
 *
 * The shell starts it in the background and ends at once, so this never waits for the browser. Its
 * output is dropped, because it would appear in the middle of a terminal interface.
 */
void open_in_browser(const std::filesystem::path &page)
{
    constexpr auto script = R"(command -v "$0" >/dev/null || exit 1; "$0" "$1" >/dev/null 2>&1 &)";
    const auto file = page.string();
    const char *arguments[]{"sh", "-c", script, opener, file.c_str(), nullptr};
    pid_t shell{};
    /* posix_spawn takes char *const * for historical reasons and does not change the text. */
    const int error = posix_spawn(&shell, "/bin/sh", nullptr, nullptr, const_cast<char *const *>(arguments), environ);
    if (error)
    {
        throw std::system_error(error, std::generic_category(), "Opening the browser failed");
    }
    int status{};
    waitpid(shell, &status, 0);
    if (status)
    {
        throw std::runtime_error(
            std::format("Opening the browser needs the program {}. The page is in {}", opener, file));
    }
}
} // namespace

std::string html(const figure &fig)
{
    constexpr std::string_view still_style = "#plot { height: 100vh }";
    constexpr std::string_view still_script = R"(
Plotly.newPlot("plot", plot.data, plot.layout, config);
)";
    const bool animated = !fig.times().empty();
    return std::format(R"(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Plots</title>
<style>
body {{ margin: 0 }}
{2}
</style>
<!-- Use a copy of Plotly next to this page. Without one, load the same version from the internet. -->
<script src="plotly-{0}.min.js"></script>
<script>
if (typeof Plotly === "undefined") {{
    document.write('<script src="https://cdn.plot.ly/plotly-{0}.min.js"><\/script>');
}}
</script>
</head>
<body>
<div id="plot"></div>
{3}<script>
const plot = {1};
const config = {{responsive: true, scrollZoom: true}};
if (typeof Plotly === "undefined") {{
    document.getElementById("plot").textContent =
        "This page needs the internet, or the file plotly-{0}.min.js next to it.";
}} else {{{4}}}
</script>
</body>
</html>
)",
                       script_version, escape_tags(json(fig)), animated ? player_style() : std::string(still_style),
                       animated ? player_controls : "", animated ? player_script : still_script);
}

void save(const figure &fig, std::filesystem::path name, const std::filesystem::path &directory)
{
    name = detail::output_name(std::move(name), ".html");
    const auto page = html(fig);
    if (!directory.empty())
    {
        std::filesystem::create_directories(directory);
    }
    write(directory / name, page);
}

void show(const figure &fig)
{
    const auto page = temporary_page();
    write(page, html(fig));
    open_in_browser(page);
}
} // namespace plots::plotly
