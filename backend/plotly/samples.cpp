/** @file
 * Store the samples of an item in the arrays of a trace.
 */
#include "samples.h"
#include "detail/range_views.h"
#include "schema.h"

#include <format>
#include <limits>

namespace plots::plotly
{
std::vector<entry> every_sample(const drawn_item &item)
{
    std::vector<entry> result(item.data.x.size());
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        result[i].sample = i;
    }
    return result;
}

std::vector<entry> marked_with_gaps(const drawn_item &item)
{
    std::vector<entry> result;
    const auto [start, stride] = detail::marker_steps(item.style.appearance);
    for (const auto i : detail::strided_indices(start, item.data.x.size(), stride))
    {
        result.push_back({i});
        result.push_back({i, true});
    }
    return result;
}

void add_samples(object &trace, const drawn_item &item, std::span<const entry> entries)
{
    const auto store = [&](const char *name, samples values) {
        auto &stored = trace[name] = object::array();
        for (const auto &[sample, gap] : entries)
        {
            /* A NaN becomes null in the page, which is a gap. */
            stored.push_back(gap ? std::numeric_limits<double>::quiet_NaN() : values[sample]);
        }
    };
    const auto [x, y, z] = item.data.coordinates();
    store(key::x, x);
    store(key::y, y);
    if (!z.empty())
    {
        store(key::z, z);
    }
    if (const auto *extra = item.style.appearance.tooltip())
    {
        trace[key::hover_values] = list(entries, [&](std::size_t i) { return extra->values()[i]; });
        trace[key::hover_text] =
            std::format("x = %{{x}}<br>y = %{{y}}<br>{}{} = %{{customdata:.6~g}} {}", z.empty() ? "" : "z = %{z}<br>",
                        plain_text(extra->name()), plain_text(extra->unit()));
    }
}

object path(detail::marked_samples stored, int size)
{
    const auto &[first, every] = stored;
    return {{"show", "path"}, {"first", first}, {"every", every}, {"size", size}};
}

object color_values(const drawn_item &item, std::span<const entry> entries)
{
    const auto values = item.style.mapped->field.values();
    return list(entries, [&](std::size_t i) { return place(values[i], item.place.fig.log_colors()); });
}
} // namespace plots::plotly
