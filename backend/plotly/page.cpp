/** @file
 * Put figures in a web page, save the page and open it in the browser.
 */
#include "page.h"
#include "backend/output_file.h"
#include "base64.h"
#include "browser.h"
#include "parts.h"
#include "player.h"
#include "plots/plotly.h"
#include "schema.h"
#include "values.h"

#include <algorithm>
#include <atomic>
#include <format>
#include <fstream>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string_view>
#include <unistd.h>
#include <utility>

namespace plots::plotly
{
namespace
{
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
    const auto font = read(path);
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

/**
 * Highlight the entry of a legend that is under the mouse, unless the legend has it off.
 *
 * Plotly has no setting for this. The class of the entries is not part of its public interface: check it when
 * script_version changes.
 */
std::string highlight_style(const matrix &figures, const theme &colors)
{
    std::string rules;
    const auto add = [&](const legend &options, const std::string &id) {
        if (options.highlight)
        {
            rules += std::format("\n.{} .legendtoggle:hover {{ fill: {} !important; fill-opacity: .5 !important }}", id,
                                 css(colors.button));
        }
    };
    const bool shared = figures.shared_legend();
    if (shared)
    {
        add(figures.legend_options(), key::legend);
    }
    for (const auto &place : arrange(figures, colors))
    {
        if (!shared || place.inset)
        {
            add(place.fig.legend_options(), place.id(key::legend));
        }
    }
    return rules;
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

// Plotly 4.4.0 stops with an error when a line across the whole plot belongs between the grid and the data. So it
// draws them below the grid, and this moves them up. The layers are not part of Plotly's public interface: check
// this when script_version changes.
function raiseLines() {
    for (const [index, {xref, yref}] of (plot.layout.shapes ?? []).entries()) {
        const subplot = (xref + yref).replace(" domain", "");
        const line = canvas.querySelector(`.layer-below .shapelayer > [data-index="${index}"]`);
        const layer = canvas.querySelector(`.subplot.${subplot} .layer-between .shapelayer`);
        if (line && layer) {
            layer.append(line);
        }
    }
}

// Load the font of the page first, because Plotly measures its text only once.
const start = data => Promise.all([...document.fonts].map(font => font.load()))
    .catch(() => {})
    .then(() => Plotly.newPlot(canvas, data, plot.layout, plot.config))
    .then(() => {
        limitMouse(allowed);
        raiseLines();
        canvas.on("plotly_afterplot", raiseLines);
    });
)js";

/// Name a page after this process and a counter, so that two plots never replace each other.
std::filesystem::path temporary_page()
{
    static std::atomic<unsigned> count{};
    return std::filesystem::temp_directory_path() / std::format("plot-{}-{}.html", getpid(), ++count);
}

/// Give the page the size of the picture, because a browser without a window shows less than that.
std::string picture_style(const picture &still)
{
    return std::format("\nhtml, body {{ width: {}px; height: {}px; overflow: hidden{} }}", still.width, still.height,
                       still.transparent ? "; background: transparent" : "");
}

/** Take the background away. The legend keeps its own, as in ImPlot. */
constexpr std::string_view transparent_script = R"js(
const clear = "rgba(0, 0, 0, 0)";
Object.assign(plot.layout, {paper_bgcolor: clear, plot_bgcolor: clear});
Object.keys(plot.layout).filter(name => name.startsWith("scene")).forEach(name => plot.layout[name].bgcolor = clear);
)js";

/// Write how the page starts: it plays, or it stops at one moment and says that the picture is ready.
std::string start_script(bool animated, const std::optional<picture> &still)
{
    if (!still)
    {
        return animated ? "timeNotes();\nstart(frame(shown)).then(() => run(true));\n" : "start(plot.data);\n";
    }
    const auto drawn = std::format("console.log(\"{}\")", report::drawn);
    const auto first = animated ? std::format("elapsed = {} * seconds;\nshown = visible();\ntimeNotes();\n"
                                              "start(frame(shown)).then(() => run(false))",
                                              still->fraction)
                                : std::string("start(plot.data)");
    return std::format("{}{}.then(() => {});\n", still->transparent ? transparent_script : "", first, drawn);
}

/// Check whether a figure or one of its insets is animated.
bool moves(const figure &fig)
{
    return !fig.times().empty() ||
           std::ranges::any_of(fig.insets(), [](const auto &inset) { return moves(*inset.content); });
}
} // namespace

std::string read(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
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

std::string html(const matrix &figures, const window &settings, const std::optional<picture> &still)
{
    const bool animated = std::ranges::any_of(figures.figures(), moves);
    return std::format(
        R"(<!DOCTYPE html>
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
{8}}} else {{{6}{7}{9}}}
</script>
</body>
</html>
)",
        script_version,
        page_style(settings) + highlight_style(figures, settings.theme) + (still ? picture_style(*still) : ""),
        settings.input ? "" : " inert", animated ? player_controls : "", escape_tags(json(figures, settings)),
        allowed(settings), drawing_script, animated ? player_script : "",
        still ? std::format("    console.log(\"{}\");\n", report::no_plotly) : "", start_script(animated, still));
}

void save(const matrix &figures, const output &options)
{
    const auto &[file, folder, settings, width, height, transparent, fraction] = options;
    const auto name = detail::output_name(options);
    if (name.extension() == detail::page_ending)
    {
        using normal = detail::default_picture;
        detail::throw_if(width != normal::width || height != normal::height || transparent ||
                             fraction != normal::fraction,
                         "Width, height, transparent and fraction are only for PNG files");
        const auto page = html(figures, settings);
        return write(detail::prepare_folder(options, name), page);
    }
    detail::check_picture(options);
    const picture still{width, height, transparent, fraction};
    const auto page = html(figures, settings, still);
    take_picture(page, still, detail::prepare_folder(options, name));
}

void show(const matrix &figures, const window &settings)
{
    const auto page = temporary_page();
    write(page, html(figures, settings));
    open_in_browser(page);
}
} // namespace plots::plotly
