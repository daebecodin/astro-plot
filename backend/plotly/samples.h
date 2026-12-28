/** @file
 * What a trace stores for each sample: coordinates, colors and the extra value for the tooltip.
 */
#pragma once

#include "backend/appearance.h"
#include "parts.h"

#include <cstddef>
#include <span>
#include <vector>

namespace plots::plotly
{
/** One place in the arrays of a trace: a sample, or the gap after it. Plotly does not draw a line across a gap. */
struct entry
{
    std::size_t sample;
    bool gap{};
};

/// Write one value per entry. A gap repeats the value of its sample, because all arrays need the same length.
object list(std::span<const entry> entries, auto value_of)
{
    auto result = object::array();
    for (const auto &item : entries)
    {
        result.push_back(value_of(item.sample));
    }
    return result;
}

/** One line or set of points and what its look depends on. */
struct drawn_item
{
    const pane &place;
    const detail::curve &data;
    const detail::item_style &style;
    rgb color; /**< For everything that has no color of its own. */

    /// Borrow the settings of single points. Without any, all lists are empty.
    [[nodiscard]] const point_style &points() const
    {
        static const point_style none;
        const auto *points = style.appearance.points();
        return points ? *points : none;
    }
};

/// List every sample of an item.
std::vector<entry> every_sample(const drawn_item &item);

/// List only the samples with a marker, each followed by a gap. The trace can then have a line that is not drawn.
std::vector<entry> marked_with_gaps(const drawn_item &item);

/// Store the coordinates of these entries, and the extra value for the tooltip.
void add_samples(object &trace, const drawn_item &item, std::span<const entry> entries);

/// Tell the page that a trace shows all its entries up to the current sample. Each sample fills `size` entries.
object path(detail::marked_samples stored, int size);

/// Place the color_by() value of each entry on the color scale of the pane.
object color_values(const drawn_item &item, std::span<const entry> entries);
} // namespace plots::plotly
