/** @file
 * Draw interactive legend entries and map shared labels to pane-local visibility flags.
 */
#include "colors.h"
#include "detail/flags.h"
#include "detail/range_views.h"
#include "drawing.h"
#include "stroke.h"

#include <utility>

namespace plots::detail
{
namespace
{
/** Proportions of a legend. Lengths in font units scale with the legend's text size. */
struct legend_layout
{
    static constexpr float sample = 3; /**< Width of the stroke and marker sample, in font sizes. */

    /* A pane smaller than this, in font sizes, has no room for a readable entry. */
    static constexpr float min_width = 7, min_height = 3;

    /* The largest share of the pane a legend may cover before it scrolls. */
    static constexpr float max_width = .85f, max_height = .55f;

    static constexpr float scrollbar = 16;    /**< Space reserved for a scrollbar, in pixels. */
    static constexpr float max_marker = .45f; /**< Largest marker radius that fits a row, in font sizes. */
};

/** Sizes in pixels shared by every entry of one legend. */
struct legend_metrics
{
    float font, pad, gap, sample, row;

    /// Resolve the sizes from the legend options and the current font.
    explicit legend_metrics(const legend &options)
        : font(options.size().value_or(ImGui::GetFontSize())), pad(options.padding()), gap(options.spacing()),
          sample(legend_layout::sample * font), row(font + gap)
    {
    }

    /// Measure an entry with its sample and label.
    [[nodiscard]] float length(std::string_view label) const
    {
        const auto text = ImGui::GetFont()->CalcTextSizeA(font, FLT_MAX, 0, label.data(), label.data() + label.size());
        return text.x + sample + gap;
    }
};

/** Fit the content and an optional scrollbar into the space a legend may cover. */
float legend_length(float content, float largest, bool scrollbar)
{
    return std::min(largest, content + (scrollbar ? legend_layout::scrollbar : 0));
}

/** Place a box at the start, middle or end of a padded span, for slots 0, 1 and 2. */
float anchored(float origin, float space, float length, float pad, int slot)
{
    return origin + pad + (space - length - 2 * pad) * slot / 2;
}

/// Size the legend to its entries and anchor it inside the pane.
viewport legend_box(const matrix &layout, const legend_rows &rows, viewport rect, const legend &options,
                    const legend_metrics &metrics)
{
    const auto &[origin, size] = rect;
    const auto &[x, y] = origin;
    const auto &[width, height] = size;
    const bool across = options.is_horizontal();
    float content = 0;
    for (const auto &entry : rows)
    {
        const auto [pane, item] = entry.front();
        const float length = metrics.length(entry_name(layout.figures()[pane], item));
        content = across ? content + length + metrics.gap : std::max(content, length);
    }
    const float desired = metrics.row * (across ? 1 : rows.size()) + 2 * metrics.pad;
    const float h = legend_length(desired, height * legend_layout::max_height, across);
    const float w = legend_length(content + 2 * metrics.pad, width * legend_layout::max_width, h < desired);
    const auto slot = std::to_underlying(options.location());
    return {{anchored(x, width, w, metrics.pad, slot % 3), anchored(y, height, h, metrics.pad, slot / 3)}, {w, h}};
}

/// Draw a miniature stroke and marker using the plotted item's appearance.
void swatch(const figure &fig, int index, std::span<const ImU32> colors, ImVec2 origin, float size)
{
    const auto guide = std::size_t(index) >= fig.styles().size();
    item_style reference{primitive::line, {}};
    if (guide)
    {
        const auto &ink = fig.guides()[index - fig.styles().size()].appearance;
        reference.appearance = ink;
        if (!ink.color())
        {
            reference.appearance.color(gray);
        }
    }
    const auto &settings = guide ? reference : fig.styles()[index];
    const auto &appearance = settings.appearance;
    auto &list = *ImGui::GetWindowDrawList();
    const auto [x, y] = origin;
    const auto base = ImGui::ColorConvertFloat4ToU32(item_color(appearance, fig.spatial(), index, false));
    const auto paint = [&](double t) {
        return colors.empty() ? base : colors[static_cast<std::size_t>(t * (colors.size() - 1))];
    };
    if (settings.kind == primitive::line)
    {
        stroke line(appearance.pattern().value_or(pattern::solid));
        line.edge(size, 0, 1, [&](double a, double b) {
            list.AddLine({x + size * float(a), y}, {x + size * float(b), y}, paint((a + b) / 2),
                         line_width(appearance));
        });
    }
    if (settings.kind == primitive::quiver)
    {
        /* The arrows have no order, so a mapped field shows the middle of its palette. */
        const auto map = colormap_id(fig.colormap(), fig.reversed());
        const auto color =
            colors.empty() ? base : ImGui::ColorConvertFloat4ToU32(ImPlot::SampleColormap(.5f, map));
        draw_arrow(list, origin, {x + size, y}, line_width(appearance), color);
        return;
    }
    const bool marked = settings.kind == primitive::scatter || appearance.marker_every() || appearance.marker_offset();
    const auto shape = appearance.marker().value_or(marked ? marker::circle : marker::none);
    draw_symbol(list, {x + size / 2, y}, shape, appearance, paint(.5),
                std::min(marker_radius(appearance), legend_layout::max_marker * ImGui::GetFontSize()));
}

/// Show or hide an entry in every pane that contains it.
void toggle(const legend_entry &entry, std::span<figure_cache> caches)
{
    const auto visibility = [&](std::size_t pane, std::size_t item) { return caches[pane].hidden[item]; };
    const auto [first, item] = entry.front();
    const bool hide = !visibility(first, item);
    for (const auto &[pane, series] : entry)
    {
        visibility(pane, series) = hide;
    }
}

/// Draw one clickable entry. `width` is the space available inside the legend.
void draw_entry(const figure &fig, std::span<figure_cache> caches, const legend_entry &entry, const legend &options,
                const legend_metrics &metrics, float width)
{
    const auto [pane, item] = entry.front();
    const auto &cache = caches[pane];
    const auto label = entry_name(fig, item);
    const auto [x, y] = ImGui::GetCursorScreenPos();
    const float length = metrics.length(label), middle = y + metrics.row / 2;
    ImGui::InvisibleButton("entry", {options.is_horizontal() ? length : std::max(1.f, width), metrics.row});
    if (ImGui::IsItemClicked() && options.is_interactive())
    {
        toggle(entry, caches);
    }
    auto &list = *ImGui::GetWindowDrawList();
    const bool hovered = ImGui::IsItemHovered();
    if (hovered && options.highlights())
    {
        list.AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), ImGui::GetColorU32(ImGuiCol_Header));
    }
    if (hovered && length > width)
    {
        ImGui::SetTooltip("%s", label.data());
    }
    const auto ink = ImGui::GetColorU32(cache.hidden[item] ? ImGuiCol_TextDisabled : ImGuiCol_Text);
    const std::span<const ImU32> paint =
        item < cache.samples.size() ? std::span<const ImU32>(cache.samples[item]) : std::span<const ImU32>{};
    swatch(fig, static_cast<int>(item), paint, {x, middle}, metrics.sample);
    list.AddText(ImGui::GetFont(), metrics.font, {x + metrics.sample + metrics.gap, y + metrics.gap / 2}, ink,
                 label.data(), label.data() + label.size());
    if (cache.hidden[item])
    {
        list.AddLine({x, middle}, {x + length, middle}, ink);
    }
}
} // namespace

/// Resolve a legend label for a dataset or reference guide.
std::string_view entry_name(const figure &fig, std::size_t item)
{
    if (item < fig.lines().size())
    {
        return fig.lines()[item]->label;
    }
    const auto &guide = fig.guides()[item - fig.lines().size()];
    return guide.in_legend ? std::string_view(guide.label) : std::string_view{};
}

/** Shared and local legends use the same placement, interaction and swatches. */
void draw_legend(const matrix &layout, std::span<figure_cache> caches, const legend_rows &rows, viewport rect,
                 const legend &options, const theme &colors)
{
    const auto &[width, height] = rect.size;
    const legend_metrics metrics(options);
    if (rows.empty() || width < legend_layout::min_width * metrics.font ||
        height < legend_layout::min_height * metrics.font)
    {
        return;
    }
    const auto [corner, size] = legend_box(layout, rows, rect, options, metrics);
    const auto [bg, edge] = colors.legend_colors();
    ImGui::SetCursorScreenPos(corner);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, rgba(options.background().value_or(bg)));
    ImGui::PushStyleColor(ImGuiCol_Border, rgba(options.border().value_or(edge)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {metrics.pad, metrics.pad});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
    const bool across = options.is_horizontal();
    const int flags = combine_flags(
        {{true, ImGuiWindowFlags_NoSavedSettings}, {across, ImGuiWindowFlags_HorizontalScrollbar}});
    if (ImGui::BeginChild("##legend", size, ImGuiChildFlags_Borders, flags))
    {
        for (const auto &[i, entry] : enumerate(rows))
        {
            const auto [pane, item] = entry.front();
            if (i && across)
            {
                ImGui::SameLine(0, metrics.gap);
            }
            ImGui::PushID(static_cast<int>(i));
            draw_entry(layout.figures()[pane], caches, entry, options, metrics, size.x - 2 * metrics.pad);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}
} // namespace plots::detail
