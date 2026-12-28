/** @file
 * Put figures in a web page, save the page and open it in the browser.
 */
#include "backend/output_name.h"
#include "base64.h"
#include "player.h"
#include "plots/plotly.h"
#include "schema.h"
#include "values.h"

#include <algorithm>
#include <atomic>
#include <format>
#include <fstream>
#include <iterator>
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

/// Read a font file and put it into the page. A browser may not load one from elsewhere on the disk.
std::string font_face(const std::string &path)
{
    if (path.empty())
    {
        return {};
    }
    std::ifstream file(path, std::ios::binary);
    const std::string font{std::istreambuf_iterator<char>(file), {}};
    constexpr std::string_view collection = "ttcf"; /* A file with several fonts starts with this. */
    if (font.empty() || font.starts_with(collection))
    {
        throw std::invalid_argument("Unable to load plot font: " + path + ". A page needs a .ttf or .otf file");
    }
    return std::format("@font-face {{ font-family: {}; src: url(data:font/ttf;base64,{}) }}\n", value::page_font,
                       base64(std::as_bytes(std::span(font))));
}

/// Style the page and the controls below the plot in the colors of the theme.
std::string page_style(const window &settings)
{
    const auto &colors = settings.theme;
    return font_face(settings.font) +
           std::format("body {{ margin: 0; height: 100vh; display: flex; flex-direction: column;\n"
                       "       background: {}; color: {}; font: 14px {}, sans-serif }}\n"
                       "#plot {{ flex: 1; min-height: 0 }}\n"
                       "#controls {{ display: {}; gap: 12px; align-items: center; padding: 8px 16px }}\n"
                       "#slider {{ flex: 1; accent-color: {} }}\n"
                       "#clock {{ min-width: 12em; font-variant-numeric: tabular-nums }}",
                       css(colors.frame), css(colors.text), value::page_font, settings.playback ? "flex" : "none",
                       css(colors.accent));
}

/// Write which movements of the mouse the window allows, for the script below.
std::string allowed(const window &settings)
{
    return std::format("{{zoom: {}, pan: {}, rotate: {}}}", settings.zoom, settings.pan, settings.rotate);
}

/** Draw the plot. Both kinds of pages, still and animated, use these functions. */
constexpr std::string_view drawing_script = R"js(
// Find the 3D views. They are not part of Plotly's public interface: check every use of this when script_version
// changes.
const scenes = () => canvas._fullLayout._subplots.gl3d.map(name => canvas._fullLayout[name]._scene);

// Plotly also zooms, pans and turns with other mouse buttons and with Shift, Ctrl and Alt. Stop what the window
// does not allow.
function limitMouse({zoom, pan, rotate}) {
    for (const {camera} of scenes()) {
        Object.assign(camera, {zoomSpeed: Number(zoom), translateSpeed: Number(pan), rotateSpeed: Number(rotate)});
    }
    const zoomsBox = event => event.shiftKey && event.target.closest(".draglayer");
    if (!zoom) {
        canvas.addEventListener("mousedown", event => zoomsBox(event) && event.stopPropagation(), true);
    }
}

// Load the font of the page first, because Plotly measures its text only once.
const start = data => Promise.all([...document.fonts].map(font => font.load()))
    .catch(() => {})
    .then(() => Plotly.newPlot(canvas, data, plot.layout, plot.config))
    .then(() => limitMouse(allowed));
)js";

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

/// Check whether a figure or one of its insets is animated.
bool moves(const figure &fig)
{
    return !fig.times().empty() ||
           std::ranges::any_of(fig.insets(), [](const auto &inset) { return moves(*inset.content); });
}
} // namespace

std::string html(const matrix &figures, const window &settings)
{
    constexpr std::string_view still_script = "start(plot.data);\n";
    const bool animated = std::ranges::any_of(figures.figures(), moves);
    return std::format(R"(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Plots</title>
<style>
{1}
</style>
<!-- Use a copy of Plotly next to this page. Without one, load the same version from the internet. -->
<script src="plotly-{0}.min.js"></script>
<script>
if (typeof Plotly === "undefined") {{
    document.write('<script src="https://cdn.plot.ly/plotly-{0}.min.js"><\/script>');
}}
</script>
</head>
<body{2}>
<div id="plot"></div>
{3}<script>
const plot = {4};
const allowed = {5};
const canvas = document.getElementById("plot");
if (typeof Plotly === "undefined") {{
    canvas.textContent = "This page needs the internet, or the file plotly-{0}.min.js next to it.";
}} else {{{6}{7}}}
</script>
</body>
</html>
)",
                       script_version, page_style(settings), settings.input ? "" : " inert",
                       animated ? player_controls : "", escape_tags(json(figures, settings)), allowed(settings),
                       drawing_script, animated ? player_script : still_script);
}

void save(const matrix &figures, std::filesystem::path name, const std::filesystem::path &directory,
          const save_options &options)
{
    detail::throw_if(name.extension() == ".png", "Plotly cannot export PNG files. Save as .html, or use "
                                                 "{.backend = plots::backend::implot}");
    name = detail::output_name(std::move(name), ".html");
    const auto page = html(figures, options.window);
    if (!directory.empty())
    {
        std::filesystem::create_directories(directory);
    }
    write(directory / name, page);
}

void show(const matrix &figures, const window &settings)
{
    const auto page = temporary_page();
    write(page, html(figures, settings));
    open_in_browser(page);
}
} // namespace plots::plotly
