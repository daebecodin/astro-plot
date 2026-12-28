/** @file
 * Map marker presets to native symbols and render custom 2D glyphs in screen pixels.
 */
#include "colors.h"
#include "detail/flags.h"
#include "detail/range_views.h"
#include "drawing.h"

#include <numbers>
#include <utility>

namespace plots::detail
{
namespace
{
/** Corners evenly spaced around a circle. Angles are in radians and grow clockwise on the screen. */
struct outline
{
    static constexpr float quarter = std::numbers::pi_v<float> / 2;

    int corners;
    float angle{-quarter}; /**< Direction of the first corner. The default points up. */
    float scale{1};        /**< Circle radius relative to the marker radius. */
};

/// Describe the markers drawn as a filled polygon. The others have no outline.
constexpr std::optional<outline> polygon(marker shape)
{
    constexpr float quarter = outline::quarter;
    switch (shape)
    {
    case marker::square:
        return outline{4, quarter / 2, std::numbers::sqrt2_v<float>}; /* The half side then equals the radius. */
    case marker::diamond:
        return outline{4};
    case marker::up:
        return outline{3};
    case marker::down:
        return outline{3, quarter};
    case marker::left:
        return outline{3, 2 * quarter};
    case marker::right:
        return outline{3, 0};
    case marker::star:
        return outline{10};
    case marker::pentagon:
        return outline{5};
    case marker::hexagon:
        return outline{6};
    default:
        return std::nullopt;
    }
}
} // namespace

/** Shared geometry for 2D plot symbols and legend samples. */
void draw_symbol(ImDrawList &list, ImVec2 center, marker shape, const style &appearance, ImU32 color, float radius)
{
    if (shape == marker::none)
    {
        return;
    }
    const auto [x, y] = center;
    const auto alpha = marker_alpha(appearance);
    const auto paint = [&](std::optional<rgb> value) {
        return with_alpha(value.transform(packed).value_or(color), alpha);
    };
    const auto edge = paint(appearance.marker_edge());
    const auto fill = appearance.is_hollow() ? 0u : paint(appearance.marker_fill());
    const float width = appearance.marker_width().value_or(line_width(appearance));
    const auto bar = [&](float dx, float dy) { list.AddLine({x - dx, y - dy}, {x + dx, y + dy}, edge, width); };
    constexpr float diagonal = 1 / std::numbers::sqrt2_v<float>; /* A cross then reaches the same radius as a plus. */
    constexpr float star_inner = .42f;                           /* Inner corners of a star relative to its points. */
    if (const auto corners = polygon(shape))
    {
        const auto &[count, angle, scale] = *corners;
        std::array<ImVec2, 10> points;
        for (int i = 0; i < count; ++i)
        {
            const float theta = angle + 2 * std::numbers::pi_v<float> * i / count;
            const float r = shape == marker::star && i % 2 ? star_inner * radius : scale * radius;
            points[i] = on_circle(center, r, theta);
        }
        if (shape == marker::star)
        {
            list.AddConcavePolyFilled(points.data(), count, fill);
        }
        else
        {
            list.AddConvexPolyFilled(points.data(), count, fill);
        }
        list.AddPolyline(points.data(), count, edge, width, ImDrawFlags_Closed);
        return;
    }
    const auto upright = [&] {
        bar(0, radius);
        bar(radius, 0);
    };
    const auto diagonals = [&] {
        bar(radius * diagonal, radius * diagonal);
        bar(radius * diagonal, -radius * diagonal);
    };
    switch (shape)
    {
    case marker::circle:
        list.AddCircleFilled(center, radius, fill);
        list.AddCircle(center, radius, edge, 0, width);
        break;
    case marker::vertical:
        bar(0, radius);
        break;
    case marker::horizontal:
        bar(radius, 0);
        break;
    case marker::plus:
        upright();
        break;
    case marker::cross:
        diagonals();
        break;
    case marker::asterisk:
        upright();
        diagonals();
        break;
    default:
        break;
    }
}

namespace
{
/// Resolve the marker style at a given sample index.
style point_ink(const item_appearance &appearance, std::size_t i)
{
    style ink = appearance;
    if (const auto *points = appearance.points())
    {
        if (!points->fills.empty() && !ink.is_hollow())
        {
            ink.marker_fill(points->fills[i]);
        }
        if (!points->edges.empty())
        {
            ink.marker_edge(points->edges[i]);
        }
        if (!points->sizes.empty())
        {
            ink.marker_size(points->sizes[i]);
        }
        if (!points->opacity.empty())
        {
            ink.marker_opacity(sample_alpha(marker_alpha(appearance), points->opacity, i));
        }
    }
    return ink;
}

/// Project and clip custom planar symbols at the requested sampling stride.
void symbols_2d(const drawing &item, marker shape, marked_samples selection)
{
    const auto &[start, stride] = selection;
    const auto &appearance = item.settings().appearance;
    const auto [x, y, z] = item.coordinates();
    auto &list = *ImGui::GetWindowDrawList();
    const auto radius = marker_radius(appearance);
    const auto base = ImGui::ColorConvertFloat4ToU32(item_color(appearance, false, item.index, true));
    if (item.fig.clipped())
    {
        list.PushClipRect(item.rect.origin, item.rect.end(), true);
    }
    for (const auto i : strided_indices(start, item.count, stride))
    {
        const auto center = ImPlot::PlotToPixels(x[i], y[i]);
        if (!item.rect.contains(center))
        {
            continue;
        }
        auto ink = point_ink(appearance, i);
        draw_symbol(list, center, shape, ink, item.colors ? item.colors[i] : base, ink.marker_size().value_or(radius));
    }
    if (item.fig.clipped())
    {
        list.PopClipRect();
    }
}

/// Resolve the size, edge and fill of every selected sample.
void collect_styles(const drawing &item, auto selected, batch &scratch)
{
    const auto &appearance = item.settings().appearance;
    const auto base = ImGui::ColorConvertFloat4ToU32(item_color(appearance, item.fig.spatial(), item.index, true));
    for (const auto i : selected)
    {
        const auto local = point_ink(appearance, i);
        const auto paint = [&](std::optional<rgb> value) {
            /* Prefer an explicit edge or fill color, then the mapped color, then the series color. */
            const auto color = value.transform(packed).value_or(item.colors ? item.colors[i] : base);
            return with_alpha(color, marker_alpha(local));
        };
        scratch.sizes.push_back(marker_radius(local));
        scratch.edges.push_back(paint(local.marker_edge()));
        scratch.fills.push_back(local.is_hollow() ? 0 : paint(local.marker_fill()));
    }
}

/// Build the native marker settings, replacing the shared style with collected per-sample styles.
template <class Spec> Spec marker_spec(const drawing &item, ImU32 *paint, batch &scratch)
{
    const auto &appearance = item.settings().appearance;
    auto spec = specification<Spec>(appearance, paint, true, item.index);
    if (!scratch.sizes.empty())
    {
        spec.MarkerSizes = scratch.sizes.data();
        spec.MarkerLineColors = scratch.edges.data();
        if (!appearance.is_hollow())
        {
            spec.MarkerFillColors = scratch.fills.data();
        }
    }
    return spec;
}
} // namespace

/// Select which of the first `count` samples show a marker, or nothing if none of them does.
std::optional<marked_samples> select_markers(const figure &fig, const item_style &item, std::size_t count)
{
    const auto &ink = item.appearance;
    const bool newest = marks_endpoint(item);
    /* The newest sample needs a clock to follow, or a dataset that is a single point. */
    const bool still = newest && fig.times().empty() && count > 1;
    if (ink.marker() == marker::none || marker_alpha(ink) == 0 || still)
    {
        return std::nullopt;
    }
    const int start = newest ? static_cast<int>(count) - 1 : ink.marker_offset().value_or(0);
    if (std::cmp_greater_equal(start, count))
    {
        return std::nullopt;
    }
    return marked_samples{start, ink.marker_every().value_or(1)};
}

/// Render selected symbols with per-sample overrides and native spatial depth sorting.
void draw_markers(const drawing &item, batch &scratch)
{
    const auto selection = select_markers(item.fig, item.settings(), item.count);
    if (!selection)
    {
        return;
    }
    const auto &appearance = item.settings().appearance;
    const auto shape = appearance.marker().value_or(marker::circle);
    if (!item.fig.spatial() && marker_id(shape, false) == ImPlotMarker_None)
    {
        symbols_2d(item, shape, *selection);
        return;
    }

    const auto &[start, stride] = *selection;
    const auto selected = strided_indices(start, item.count, stride);
    const int n = static_cast<int>(std::ranges::size(selected));
    const bool custom = appearance.points() || (item.colors && appearance.marker_opacity());
    scratch.clear();
    if (custom)
    {
        collect_styles(item, selected, scratch);
    }
    /* Every sample from `start` on is already contiguous. Only a larger stride needs a copy. */
    const auto gather = [&]<class T>(T *values, auto &buffer) -> T * {
        if (stride == 1)
        {
            return values + start;
        }
        for (const auto i : selected)
        {
            buffer.push_back(values[i]);
        }
        return buffer.data();
    };
    const auto [x, y, z] = item.coordinates();
    const auto *xs = gather(x.data(), scratch.x);
    const auto *ys = gather(y.data(), scratch.y);
    auto *paint = item.colors && !custom ? gather(item.colors, scratch.colors) : nullptr;
    if (item.fig.spatial())
    {
        auto spec = marker_spec<ImPlot3DSpec>(item, paint, scratch);
        spec.Flags = ImPlot3DScatterFlags_NoFit;
        ImPlot3D::PlotScatter(item.name(), xs, ys, gather(z.data(), scratch.z), n, spec);
    }
    else
    {
        auto spec = marker_spec<ImPlotSpec>(item, paint, scratch);
        spec.Flags = combine_flags({{true, ImPlotItemFlags_NoFit}, {!item.fig.clipped(), ImPlotScatterFlags_NoClip}});
        ImPlot::PlotScatter(item.name(), xs, ys, n, spec);
    }
}
} // namespace plots::detail
