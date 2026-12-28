/** @file
 * Describe the notes of a figure. player.h shows the ones with a time only during their part of the recording.
 */
#include "parts.h"
#include "schema.h"

namespace plots::plotly
{
namespace
{
/// Choose the edge of the text that is next to its point. Without an offset, the text is centered on it.
const char *near_edge(float offset, const char *before, const char *middle, const char *after)
{
    return offset > 0 ? before : offset < 0 ? after : middle;
}

object note(const pane &place, const detail::anchored_text &from)
{
    const auto &fig = place.fig;
    const auto &look = from.appearance;
    const auto position = [&](std::size_t dimension) {
        const bool log = detail::axis_of(fig, dimension).scaling == scale::logarithmic;
        return plotly::place(from.position[dimension], log);
    };
    const auto [right, down] = look.offset;
    constexpr int space = 3; /* Between the text and its border, in pixels, as in ImPlot. */
    object result{{key::text, plain_text(from.text)},
                  {key::x, position(0)},
                  {key::y, position(1)},
                  {key::anchor_x, near_edge(right, value::left, value::center, value::right)},
                  {key::anchor_y, near_edge(down, value::top, value::middle, value::bottom)},
                  {key::align, value::left},
                  {key::text_angle, -look.angle}, /* Plotly turns clockwise. */
                  {key::opacity, look.opacity},
                  {key::border_space, space}};
    if (fig.spatial())
    {
        result[key::z] = position(2);
    }
    else
    {
        result[key::relative_x] = place.id(key::x);
        result[key::relative_y] = place.id(key::y);
    }
    const bool arrow = look.arrow && (right != 0 || down != 0);
    result[key::show_arrow] = arrow;
    if (arrow)
    {
        constexpr int filled_head = 2, head_size = 2; /* About as large as in ImPlot. */
        result.update({{key::tail_x, right},
                       {key::tail_y, down},
                       {key::arrow_head, filled_head},
                       {key::arrow_size, head_size},
                       {key::arrow_width, 1}});
    }
    else
    {
        result.update({{key::shift_x, right}, {key::shift_y, -down}}); /* Here, up is positive. */
    }
    if (look.color)
    {
        result[key::font][key::color] = css(*look.color);
        result[key::arrow_color] = css(*look.color);
    }
    if (look.size)
    {
        result[key::font][key::size] = *look.size;
    }
    if (look.background)
    {
        result[key::background] = css(*look.background);
    }
    if (look.border)
    {
        result[key::frame_color] = css(*look.border);
    }
    if (place.clock && (from.start || from.end))
    {
        auto &time = result[key::meta] = {{"clock", *place.clock}};
        if (from.start)
        {
            time["from"] = *from.start;
        }
        if (from.end)
        {
            time["until"] = *from.end;
        }
    }
    return result;
}
} // namespace

object notes(const pane &place)
{
    auto result = object::array();
    for (const auto &from : place.fig.annotations())
    {
        result.push_back(note(place, from));
    }
    return result;
}
} // namespace plots::plotly
