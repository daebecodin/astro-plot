/** @file
 * The look of lines, and lines whose color changes from sample to sample.
 */
#pragma once

#include "samples.h"

#include <cstddef>
#include <optional>

namespace plots::plotly
{
/// Describe the color, width and dashes of a line.
object line_look(const plots::style &ink, rgb color, bool spatial);

/// Check whether color_by() or points() gives the samples different colors.
bool changes_color(const drawn_item &item);

/**
 * Add a line with changing colors, without its markers and its legend entry.
 *
 * Returns the trace that holds the whole path. A flat line has none, because it consists of one part per color.
 */
std::optional<std::size_t> add_colored_line(object &result, const drawn_item &item, bool animated);
} // namespace plots::plotly
