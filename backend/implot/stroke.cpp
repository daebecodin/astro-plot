/** @file
 * Clip and parameterize preset stroke patterns in projected pixel coordinates.
 */
#include "backend/stroke.h"
#include "colors.h"
#include "drawing.h"

namespace plots::detail
{
namespace
{
/// Dispatch coordinate buffers to the native line primitive for this dimension.
template <class Spec>
void submit(const drawing &item, const double *x, const double *y, const double *z, int count, Spec spec)
{
    if constexpr (std::same_as<Spec, ImPlot3DSpec>)
    {
        ImPlot3D::PlotLine(item.name(), x, y, z, count, spec);
    }
    else
    {
        ImPlot::PlotLine(item.name(), x, y, count, spec);
    }
}

/// Fit the original samples and submit visible strokes in bounded batches.
template <class Spec> void render(const drawing &item, batch &scratch)
{
    constexpr bool spatial = std::same_as<Spec, ImPlot3DSpec>;
    const auto &settings = item.settings();
    const auto [x, y, z] = item.coordinates();
    const auto preset =
        settings.kind == primitive::scatter ? pattern::none : settings.appearance.pattern().value_or(pattern::solid);
    auto spec = specification<Spec>(settings.appearance, item.colors, false, item.index);
    if (preset == pattern::solid)
    {
        submit(item, x.data(), y.data(), z.data(), item.count, spec);
        return;
    }

    // Fit original data even when an extremum falls in a gap or between markers.
    auto fit = spec;
    fit.LineWeight = 0;
    submit(item, x.data(), y.data(), z.data(), item.count, fit);
    if (preset == pattern::none || item.count < 2)
    {
        return;
    }

    const auto &[origin, size] = item.rect;
    const auto [left, top] = origin;
    const auto [width, height] = size;
    const auto pad = spec.LineWeight;
    const auto x_scale = item.fig.xaxis().scaling, y_scale = item.fig.yaxis().scaling;
    const auto z_scale = item.fig.zaxis().scaling;
    if constexpr (spatial)
    {
        spec.Flags = ImPlot3DLineFlags_Segments | ImPlot3DLineFlags_NoFit;
    }
    else
    {
        spec.Flags = int(ImPlotLineFlags_Segments) | int(ImPlotItemFlags_NoFit);
    }

    scratch.clear();
    const auto flush = [&] {
        if (scratch.x.empty())
        {
            return;
        }
        spec.LineColors = item.colors ? scratch.colors.data() : nullptr;
        submit(item, scratch.x.data(), scratch.y.data(), scratch.z.data(), static_cast<int>(scratch.x.size()), spec);
        scratch.clear();
    };
    const auto project = [&](int i) {
        return spatial ? ImPlot3D::PlotToPixels(x[i], y[i], z[i]) : ImPlot::PlotToPixels(x[i], y[i]);
    };

    /* Draw in batches so a long dashed path does not have to be buffered whole. */
    constexpr std::size_t batch_vertices = 8192;
    stroke path(preset);
    auto previous = project(0);
    for (int i = 1; i < item.count; ++i)
    {
        const auto [ax, ay] = previous;
        previous = project(i);
        const auto [bx, by] = previous;
        const double distance = std::hypot(double(bx) - ax, double(by) - ay);
        if (!std::isfinite(distance))
        {
            path.reset();
            continue;
        }
        double first = 0, last = 1;
        const bool visible = clip_axis(ax, bx, left - pad, left + width + pad, first, last) &&
                             clip_axis(ay, by, top - pad, top + height + pad, first, last);
        path.edge(distance, visible ? first : 0, visible ? last : 0, [&](double begin, double end) {
            for (double t : {begin, end})
            {
                scratch.x.push_back(interpolate(x[i - 1], x[i], t, x_scale));
                scratch.y.push_back(interpolate(y[i - 1], y[i], t, y_scale));
                if constexpr (spatial)
                {
                    scratch.z.push_back(interpolate(z[i - 1], z[i], t, z_scale));
                }
            }
            // ImPlot indexes the first vertex. ImPlot3D indexes the segment.
            if (item.colors)
            {
                scratch.colors.insert(scratch.colors.end(), spatial ? 1 : 2, item.colors[i - 1]);
            }
            if (scratch.x.size() >= batch_vertices)
            {
                flush();
            }
        });
    }
    flush();
}
} // namespace

/// Submit the line using its preset pattern and the visible sample prefix.
void draw_stroke(const drawing &item, batch &scratch)
{
    if (item.fig.spatial())
    {
        render<ImPlot3DSpec>(item, scratch);
    }
    else
    {
        render<ImPlotSpec>(item, scratch);
    }
}
} // namespace plots::detail
