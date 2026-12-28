/** @file
 * Describe the arrows of a vector field, for one moment and for every time step of an animation.
 */
#include "backend/appearance.h"
#include "backend/arrowhead.h"
#include "backend/palettes.h"
#include "config/theme.h"
#include "detail/range_views.h"
#include "parts.h"
#include "schema.h"

#include <bit>
#include <limits>
#include <span>
#include <string_view>
#include <vector>

namespace plots::plotly
{
namespace
{
using detail::vector3;

/** One arrow of a time step. The color value is meaningless if the field has no color_by(). */
struct arrow
{
    detail::arrow_ends ends;
    vector3 vector;
    double color;
};

/// Collect the arrows of the last time step.
std::vector<arrow> last_arrows(const figure &fig, const detail::item_style &item)
{
    const auto &field = *item.arrows;
    const auto &[u, v, w] = field.vectors();
    const auto first = field.first(field.steps() - 1);
    std::vector<arrow> result;
    for (std::size_t entry = first; entry < first + field.count(); ++entry)
    {
        if (const auto ends = field.at(entry))
        {
            const vector3 vector{u.values()[entry], v.values()[entry], w.empty() ? 0 : w.values()[entry]};
            const double color = item.mapped ? place(item.mapped->field.values()[entry], fig.log_colors()) : 0;
            result.emplace_back(*ends, vector, color);
        }
    }
    return result;
}

/// Encode bytes as base64, the usual way to store binary data in a text file.
std::string base64(std::span<const std::byte> bytes)
{
    constexpr std::string_view digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);
    for (const auto start : detail::strided_indices(0, bytes.size(), 3))
    {
        /* Three bytes hold 24 bits, which become four digits of 6 bits. */
        const auto byte = [&](std::size_t i) { return i < bytes.size() ? std::to_integer<unsigned>(bytes[i]) : 0; };
        const unsigned group = byte(start) << 16 | byte(start + 1) << 8 | byte(start + 2);
        for (const int shift : {18, 12, 6, 0})
        {
            text += digits[group >> shift & 0b111111];
        }
    }
    const auto missing = (3 - bytes.size() % 3) % 3;
    return text.replace(text.size() - missing, missing, missing, '=');
}

/**
 * Pack numbers as 32-bit floats, which take a third of the space of text and keep seven digits.
 *
 * They are stored in units of the largest number, because a float ends at 3e38 and a force can be larger.
 */
object packed(samples values)
{
    static_assert(std::endian::native == std::endian::little, "Browsers read the lowest byte first");
    double unit = 0;
    for (const double value : values)
    {
        unit = std::isfinite(value) ? std::max(unit, std::abs(value)) : unit;
    }
    unit = unit > 0 ? unit : 1;
    std::vector<float> small;
    small.reserve(values.size());
    for (const double value : values)
    {
        small.push_back(static_cast<float>(value / unit));
    }
    return {{"unit", unit}, {"floats", base64(std::as_bytes(std::span(small)))}};
}

/// Store every time step, so that the page can place the arrows itself while it plays.
object recording(const figure &fig, const detail::curve &positions, const detail::item_style &item)
{
    const auto &field = *item.arrows;
    object result{{"count", field.count()},
                  {"equal", field.equal()},
                  {"scale", field.scale()},
                  {"head", {{"length", detail::head_share}, {"half_width", detail::head_half_width}}}};
    for (const auto &[position, vector] : std::views::zip(positions.coordinates(), field.vectors()))
    {
        if (!position.empty())
        {
            result["positions"].push_back(position);
            result["vectors"].push_back(packed(vector.values()));
        }
    }
    if (item.mapped)
    {
        std::vector<double> colors;
        for (const double value : item.mapped->field.values())
        {
            colors.push_back(place(value, fig.log_colors()));
        }
        result["colors"] = packed(colors);
    }
    return result;
}

/// Show the position and the original vector next to the mouse.
std::string hover_text(bool spatial)
{
    constexpr std::array flat{"x", "y", "u", "v"};
    constexpr std::array space{"x", "y", "z", "u", "v", "w"};
    std::string text;
    for (const auto &[i, name] : detail::enumerate(spatial ? std::span<const char *const>(space) : flat))
    {
        text += std::format("{}{} = %{{customdata[{}]:.6~g}}", i ? "<br>" : "", name, i);
    }
    return text;
}

object hover_values(const arrow &item, bool spatial)
{
    const auto &[x, y, z] = item.ends.tail;
    const auto &[u, v, w] = item.vector;
    return spatial ? object::array({x, y, z, u, v, w}) : object::array({x, y, u, v});
}

/// Add a point to the coordinates of a trace. A NaN makes a gap.
void add_point(object &trace, const vector3 &point)
{
    const auto &[x, y, z] = point;
    trace[key::x].push_back(x);
    trace[key::y].push_back(y);
    trace[key::z].push_back(z);
}

/// Start a trace without data. An array must exist even if no arrow has a direction.
object empty_trace(const char *type, std::initializer_list<const char *> arrays)
{
    object trace{{key::type, type}};
    for (const char *name : arrays)
    {
        trace[name] = object::array();
    }
    return trace;
}

object flat_arrows(std::span<const arrow> arrows, bool mapped)
{
    auto trace = empty_trace(value::quiver, {key::x, key::y, key::u, key::v, key::hover_values});
    trace[key::length_mode] = value::raw;
    for (const auto &item : arrows)
    {
        const auto &[tail, tip] = item.ends;
        const auto [u, v, w] = detail::between(tail, tip);
        trace[key::x].push_back(tail[0]);
        trace[key::y].push_back(tail[1]);
        trace[key::u].push_back(u);
        trace[key::v].push_back(v);
        trace[key::hover_values].push_back(hover_values(item, false));
        if (mapped)
        {
            trace[key::marker][key::color].push_back(item.color);
        }
    }
    return trace;
}

/// Draw the shafts in space as one line with gaps.
object shafts(std::span<const arrow> arrows, bool mapped)
{
    constexpr double gap = std::numeric_limits<double>::quiet_NaN();
    auto trace = empty_trace(value::scatter3d, {key::x, key::y, key::z, key::hover_values});
    trace[key::mode] = value::lines;
    for (const auto &item : arrows)
    {
        for (const auto &point : {item.ends.tail, detail::neck(item.ends), vector3{gap, gap, gap}})
        {
            add_point(trace, point);
            trace[key::hover_values].push_back(hover_values(item, true));
            if (mapped)
            {
                trace[key::line][key::color].push_back(item.color);
            }
        }
    }
    return trace;
}

/// Draw the heads in space as pyramids. Plotly's own cones cannot take their color from color_by().
object heads(std::span<const arrow> arrows, bool mapped)
{
    auto trace = empty_trace(value::mesh, {key::x, key::y, key::z, key::i, key::j, key::k});
    trace[key::hover] = value::skip;
    /* Without light and shadow, the heads have the colors of the color bar. */
    trace[key::lighting] = {{"ambient", 1}, {"diffuse", 0}, {"specular", 0}, {"fresnel", 0}};
    for (const auto &item : arrows)
    {
        const auto tip = trace[key::x].size();
        const auto corners = detail::head_base(item.ends);
        add_point(trace, item.ends.tip);
        for (const auto &[side, corner] : detail::enumerate(corners))
        {
            add_point(trace, corner);
            trace[key::i].push_back(tip);
            trace[key::j].push_back(tip + 1 + side);
            trace[key::k].push_back(tip + 1 + (side + 1) % corners.size());
        }
        for (std::size_t point = 0; mapped && point < 1 + corners.size(); ++point)
        {
            trace[key::intensity].push_back(item.color);
        }
    }
    return trace;
}

/// Make a legend entry that does not depend on the arrows, because those change their colors while playing.
object legend_entry(const std::string &name, rgb color, float width, bool spatial)
{
    const auto nothing = object::array({nullptr});
    object entry{{key::type, spatial ? value::scatter3d : value::scatter},
                 {key::name, name},
                 {key::legend_group, name},
                 {key::mode, value::lines},
                 {key::line, {{key::color, css(color)}, {key::width, width}}},
                 {key::x, nothing},
                 {key::y, nothing}};
    if (spatial)
    {
        entry[key::z] = nothing;
    }
    return entry;
}
} // namespace

void add_arrows(object &result, const figure &fig, std::size_t index)
{
    const auto &positions = *fig.lines()[index];
    const auto &item = fig.styles()[index];
    const auto &ink = item.appearance;
    const bool mapped = item.mapped != nullptr, spatial = fig.spatial();
    const auto color = ink.color().value_or(theme::dark.series_color(index));
    const auto width = detail::line_width(ink);

    /* A mapped field shows the middle of its palette in the legend. */
    const auto palette = detail::palette_stops(fig.colormap());
    const auto swatch = mapped ? detail::from_hex(palette[palette.size() / 2]) : color;
    result.push_back(legend_entry(positions.label, swatch, width, spatial));

    const auto add = [&](object trace, const char *show) {
        trace[key::name] = positions.label;
        trace[key::legend_group] = positions.label;
        trace[key::show_legend] = false;
        trace[key::opacity] = detail::line_alpha(ink);
        if (item.arrows->steps() > 1)
        {
            trace[key::meta] = {{"show", show}};
        }
        result.push_back(std::move(trace));
    };
    const auto paint = [&](object &look) {
        if (mapped)
        {
            look[key::color_axis] = value::shared_colors;
        }
        else
        {
            look[key::color] = css(color);
        }
    };

    const auto arrows = last_arrows(fig, item);
    if (spatial)
    {
        auto lines = shafts(arrows, mapped), tips = heads(arrows, mapped);
        paint(lines[key::line]);
        paint(tips);
        lines[key::line][key::width] = width;
        lines[key::hover_text] = hover_text(true);
        add(std::move(lines), "shafts");
        add(std::move(tips), "heads");
    }
    else
    {
        auto flat = flat_arrows(arrows, mapped);
        paint(flat[key::marker]);
        flat[key::marker][key::line] = {{key::width, width}};
        flat[key::hover_text] = hover_text(false);
        add(std::move(flat), "arrows");
    }
    if (item.arrows->steps() > 1)
    {
        /* The heads use the same recording as the shafts. */
        const auto first = result.size() - (spatial ? 2 : 1);
        result[first][key::meta].update(recording(fig, positions, item));
        if (spatial)
        {
            result.back()[key::meta]["of"] = first;
        }
    }
}
} // namespace plots::plotly
