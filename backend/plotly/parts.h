/** @file
 * The parts of a Plotly figure.
 */
#pragma once

#include "backend/bounds.h"
#include "config/window.h"
#include "figure.h"
#include "schema.h"
#include "values.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace plots::plotly
{
/** The place of a plot in shares of the page. Plotly counts y from the bottom. */
struct region
{
    limits x, y;
};

/**
 * One figure on the page.
 *
 * Plotly keeps the axes, color scales and legends of all panes in one layout and numbers them from the
 * second one on: xaxis, xaxis2, xaxis3.
 */
struct pane
{
    const figure &fig;
    std::size_t number;                 /**< Starts at 1. */
    std::optional<region> area{};       /**< Empty for the only figure, which Plotly places itself. */
    std::optional<std::size_t> clock{}; /**< Which clock of the page an animated figure follows. */
    bool inset{};                       /**< An inset does not share the axes and the legend of the matrix. */

    /// Name something that belongs to this pane.
    [[nodiscard]] std::string id(std::string name) const
    {
        return number == 1 ? name : name + std::to_string(number);
    }
};

/// Divide the page among the figures. Insets come after them, which draws them on top.
std::vector<pane> arrange(const matrix &figures, const theme &colors);

/// Describe every line, set of points and vector field. Plotly calls them traces.
object traces(std::span<const pane> panes, bool shared_legend, const theme &colors);

/// Add the traces of one vector field.
void add_arrows(object &result, const pane &place, std::size_t index, const theme &colors);

/// Add the reference planes of a plot in space. They are traces, because Plotly has no other flat areas there.
void add_planes(object &result, const pane &place);

/// Describe the reference lines of all flat plots. Plotly calls them shapes.
object reference_lines(std::span<const pane> panes, bool shared_legend);

/// Describe the notes of one figure. Plotly calls them annotations.
object notes(const pane &place);

/**
 * Put a trace or a reference line into the legend of its pane, or into the shared one.
 *
 * A shared legend shows each name once, so `earlier` has the names that are there already.
 */
void join_legend(object &entry, const pane &place, bool shared, const std::set<std::string> &earlier);

/// Light a surface without shadows, so that it has exactly its color.
inline object even_light()
{
    return {{"ambient", 1}, {"diffuse", 0}, {"specular", 0}, {"fresnel", 0}};
}

/// Return the width to ask for, so that a line is as wide as the style says.
float drawn_width(const plots::style &ink, bool spatial);

/// Return the color that stands for a whole palette in the legend.
rgb middle_color(const figure &fig);

/**
 * Make a trace that is only an entry in the legend.
 *
 * Arrows and items with changing colors need it, because Plotly has no single color for them. `look` holds the
 * mode and the line or marker to show.
 */
object legend_entry(const std::string &name, const object &look, bool spatial);

/// Let a trace follow the legend entry that its item already has, instead of adding a second one.
inline void follow_entry(object &trace, const std::string &name)
{
    trace[key::name] = name;
    trace[key::legend_group] = name;
    trace[key::show_legend] = false;
}

/// Describe everything around the data: titles, axes, colors and legends.
object layout(const matrix &figures, std::span<const pane> panes, const window &settings);

/// Check whether box_scale() changed the proportions of a 3D plot.
inline bool has_own_box(const figure &fig)
{
    constexpr std::array<double, 3> cube{1, 1, 1};
    return fig.box_scale() != cube;
}

/// Convert a position on an axis or color scale. On a log scale, Plotly wants powers of ten: 2 instead of 100.
inline double place(double value, bool logarithmic)
{
    return logarithmic ? std::log10(value) : value;
}

/// Convert both ends of a range in the same way.
inline limits place(limits range, bool logarithmic)
{
    const auto [lower, upper] = range;
    return {place(lower, logarithmic), place(upper, logarithmic)};
}
} // namespace plots::plotly
