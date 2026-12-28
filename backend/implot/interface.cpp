/** @file
 * Edit session-local plotting options without changing the source figures.
 */
#include "colors.h"
#include "detail/range_views.h"
#include "drawing.h"

#include <algorithm>
#include <utility>

namespace plots::detail
{
namespace
{
/** Smallest and largest value a slider offers. */
struct slider_range
{
    float min, max;
};

/** Ranges of the style and legend sliders, in pixels. They limit this panel only, not the plotting API. */
constexpr slider_range gap_range{0, 20}, text_range{8, 32}, width_range{.25f, 10}, radius_range{1, 24};
constexpr slider_range opacity_range{0, 1};

/** Limits a fixed axis starts from when it has none. A logarithmic axis needs positive ones. */
constexpr limits linear_start{-1, 1}, log_start{.1, 10};

/// Show a slider that keeps typed values inside its range. Report whether the value changed.
bool slide(const char *label, float &value, slider_range range, const char *format)
{
    const auto &[min, max] = range;
    return ImGui::SliderFloat(label, &value, min, max, format, ImGuiSliderFlags_AlwaysClamp);
}

/// Edit a normalized color and store the selected byte channels.
bool edit_color(const char *label, rgb &color)
{
    auto &[r, g, b] = color;
    float channels[]{channel_fraction(r), channel_fraction(g), channel_fraction(b)};
    if (!ImGui::ColorEdit3(label, channels, ImGuiColorEditFlags_NoInputs))
    {
        return false;
    }
    const auto &[red, green, blue] = channels;
    color = rgb(channel_byte(red), channel_byte(green), channel_byte(blue));
    return true;
}

/// Adjust orientation and box proportions for the active spatial pane.
void camera_controls(camera &state, std::array<double, 3> &box)
{
    auto &[elevation, azimuth] = state.angles;
    constexpr double min = -full_turn, max = full_turn, small = .05, large = 5;
    ImGui::SliderScalar("Elevation", ImGuiDataType_Double, &elevation, &min, &max, "%.1f");
    ImGui::SliderScalar("Azimuth", ImGuiDataType_Double, &azimuth, &min, &max, "%.1f");
    ImGui::SliderScalarN("Box XYZ", ImGuiDataType_Double, box.data(), 3, &small, &large, "%.2f",
                         ImGuiSliderFlags_AlwaysClamp);
}

/// Edit the legend anchor, interaction and pixel dimensions.
void legend_controls(legend &options)
{
    int location = std::to_underlying(options.location());
    if (ImGui::Combo("Position", &location,
                     "Top left\0Top\0Top right\0Left\0Center\0Right\0Bottom left\0Bottom\0Bottom right\0"))
    {
        options.position(static_cast<position>(location));
    }
    bool horizontal = options.is_horizontal(), toggle = options.is_interactive(), hover = options.highlights();
    if (ImGui::Checkbox("Horizontal", &horizontal))
    {
        options.horizontal(horizontal);
    }
    if (ImGui::Checkbox("Toggle visibility", &toggle))
    {
        options.interactive(toggle);
    }
    if (ImGui::Checkbox("Highlight", &hover))
    {
        options.highlight(hover);
    }
    float pad = options.padding(), gap = options.spacing(), size = options.size().value_or(ImGui::GetFontSize());
    if (slide("Padding", pad, gap_range, "%.0f"))
    {
        options.padding(pad);
    }
    if (slide("Spacing", gap, gap_range, "%.0f"))
    {
        options.spacing(gap);
    }
    if (slide("Text size", size, text_range, "%.0f"))
    {
        options.size(size);
    }
}

/// Update the selected item style and report whether it changed.
bool dataset_controls(item_style &item)
{
    auto &[kind, ink, mapping, arrows] = item;
    float width = line_width(ink), size = marker_radius(ink), opacity = line_alpha(ink);
    int shape = std::to_underlying(ink.marker().value_or(kind == primitive::scatter ? marker::circle : marker::none));
    if (slide("Width", width, width_range, "%.2f"))
    {
        ink.width(width);
    }
    if (!arrows && ImGui::Combo("Marker", &shape,
                     "None\0Circle\0Square\0Diamond\0Up\0Down\0Left\0Right\0Cross\0Plus\0Asterisk\0Vertical\0Horizontal"
                     "\0Star\0Pentagon\0Hexagon\0"))
    {
        ink.marker(static_cast<marker>(shape));
    }
    if (!arrows && slide("Radius", size, radius_range, "%.1f"))
    {
        ink.marker_size(size);
    }
    auto color = ink.color().value_or(white);
    if (!mapping && edit_color("Color", color))
    {
        ink.color(color);
    }
    if (!slide("Opacity", opacity, opacity_range, "%.2f"))
    {
        return false;
    }
    ink.opacity(opacity);
    return true;
}

/// Edit the session palette and theme colors.
void appearance(theme &colors)
{
    if (ImGui::Button("Dark preset"))
    {
        colors = theme::dark;
    }
    edit_color("Plot", colors.plot);
    edit_color("Frame", colors.frame);
    edit_color("Grid color", colors.grid);
    edit_color("Axes", colors.axis);
    edit_color("Text", colors.text);
    edit_color("Legend background", colors.legend);
    edit_color("Accent", colors.accent);
}
} // namespace

/** Edit only the session's figure copy. Samples and original builder settings remain unchanged. */
class controls
{
    /// Edit one axis while respecting links, focus and camera state.
    static void axis_panel(figure &fig, int i, bool linked, camera &state)
    {
        auto [axis, options] = fig.axis_settings(i);
        auto &display = axis.display;
        ImGui::BeginDisabled(linked || fig.focus().has_value() || fig.equal_scale() || fig.has_arrows());
        int selection = std::to_underlying(display.scaling);
        if (ImGui::Combo("Scale", &selection, "Linear\0Log10\0Symmetric log\0"))
        {
            const auto next = static_cast<scale>(selection);
            const auto allowed = fig.can_use_log_scale(i);
            if (next == scale::logarithmic && !allowed)
            {
                ImGui::SetTooltip("%s", allowed.error());
            }
            else
            {
                display.scaling = next;
                state.manual_zoom = false;
            }
        }
        auto [lo, hi] = display.range.value_or(display.scaling == scale::logarithmic ? log_start : linear_start);
        bool fixed = display.range.has_value();
        if (ImGui::Checkbox("Fixed range", &fixed))
        {
            if (fixed)
            {
                axis.set_limits(lo, hi);
            }
            else
            {
                display.range.reset();
            }
        }
        if (fixed)
        {
            const bool lower = ImGui::InputDouble("Lower", &lo);
            const bool upper = ImGui::InputDouble("Upper", &hi);
            if ((lower || upper) && valid_range(lo, hi, display.scaling == scale::logarithmic))
            {
                axis.set_limits(lo, hi);
            }
        }
        else
        {
            bool automatic = options.fit.value_or(fig.auto_fit()) && !state.manual_zoom;
            if (ImGui::Checkbox("Auto fit", &automatic))
            {
                options.fit = automatic;
                state.manual_zoom = false;
            }
        }
        ImGui::EndDisabled();
        ImGui::Checkbox("Invert", &options.invert);
        auto [notation, precision] = options.numbers.value_or(tick_format{});
        int type = std::to_underlying(notation);
        const bool changed = ImGui::Combo("Format", &type, "General\0Fixed\0Scientific\0");
        if (ImGui::SliderInt("Precision", &precision, 0, tick_format::max_precision, "%d",
                             ImGuiSliderFlags_AlwaysClamp) ||
            changed)
        {
            options.numbers = tick_format{static_cast<format>(type), precision};
        }
    }

    /// Edit the axes of the pane. Shared axes stay read-only because the matrix controls them.
    static void axes_section(figure &fig, const matrix &layout, camera &state)
    {
        if (!ImGui::CollapsingHeader("Axes"))
        {
            return;
        }
        for (int i = 0; i < (fig.spatial() ? 3 : 2); ++i)
        {
            if (!ImGui::TreeNode(axis_names[i]))
            {
                continue;
            }
            const bool linked = !fig.spatial() && (i ? layout.shares_y() : layout.shares_x());
            axis_panel(fig, i, linked, state);
            ImGui::TreePop();
        }
    }

    /// Show, hide and restyle datasets. A new opacity rebuilds the cached colors.
    static void datasets_section(figure &fig, figure_cache &cache)
    {
        if (!ImGui::CollapsingHeader("Datasets"))
        {
            return;
        }
        for (const auto &[i, dataset] : enumerate(fig.styles_))
        {
            ImGui::PushID(static_cast<int>(i));
            bool shown = !cache.hidden[i];
            if (ImGui::Checkbox("##visible", &shown))
            {
                cache.hidden[i] = !shown;
            }
            ImGui::SameLine();
            if (ImGui::TreeNode("series", "%s", entry_name(fig, i).data()))
            {
                if (dataset_controls(dataset))
                {
                    cache.samples.clear();
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
    }

    /// Choose the palette of mapped datasets, which rebuilds the cached colors.
    static void colormap_section(figure &fig, figure_cache &cache)
    {
        if (!ImGui::CollapsingHeader("Colormap"))
        {
            return;
        }
        int choice = std::to_underlying(fig.palette_);
        const bool changed = ImGui::Combo("Palette", &choice, palette_names.data(), int(palette_names.size()));
        if (ImGui::Checkbox("Reverse", &fig.reverse_) || changed)
        {
            fig.palette_ = static_cast<palette>(choice);
            cache.samples.clear();
        }
    }

    /// Edit the settings shared by every pane of the window.
    static void window_section(window &options)
    {
        if (!ImGui::CollapsingHeader("Window"))
        {
            return;
        }
        ImGui::Checkbox("Play button and slider", &options.playback);
        ImGui::Checkbox("Values next to the mouse", &options.hover);
        ImGui::Checkbox("Pan", &options.pan);
        ImGui::Checkbox("Zoom", &options.zoom);
        ImGui::Checkbox("Rotate", &options.rotate);
    }

    /// Hide the title and axis labels, or bring back those of the original figure.
    static void text_controls(figure &fig, const figure &original)
    {
        bool title = !fig.title_.empty();
        if (ImGui::Checkbox("Title", &title))
        {
            fig.title_ = title ? original.title_ : "";
        }
        ImGui::SameLine();
        bool labels = std::ranges::any_of(fig.axes_, [](const auto &axis) { return !axis.display.label.empty(); });
        if (ImGui::Checkbox("Axis labels", &labels))
        {
            for (std::size_t i = 0; i < fig.axes_.size(); ++i)
            {
                fig.axes_[i].display.label = labels ? original.axes_[i].display.label : "";
            }
        }
    }

  public:
    /**
     * Apply the built-in controls to the selected pane, which began as `original`.
     *
     * `shared` is the legend of all panes with its visibility, or null if each pane has its own.
     */
    static void edit(figure &fig, const figure &original, figure_cache &cache, const matrix &layout, window &options,
                     legend *shared, bool &shared_visible)
    {
        ImGui::Checkbox("Grid", &fig.grid_);
        ImGui::SameLine();
        ImGui::Checkbox("Ticks", &fig.ticks_);
        ImGui::SameLine();
        ImGui::Checkbox("Legend", shared ? &shared_visible : &fig.show_legend_);
        text_controls(fig, original);
        if (fig.spatial() && ImGui::CollapsingHeader("Camera"))
        {
            camera_controls(cache.orientation, fig.box_);
        }
        axes_section(fig, layout, cache.orientation);
        datasets_section(fig, cache);
        colormap_section(fig, cache);
        if (ImGui::CollapsingHeader("Legend options"))
        {
            legend_controls(shared ? *shared : fig.legend_);
        }
        if (ImGui::CollapsingHeader("Appearance"))
        {
            appearance(options.theme);
        }
        window_section(options);
    }
};

} // namespace plots::detail

namespace plots::implot
{
/// Draw the buttons for settings and reset, and the panel with the settings.
void playback::toolbar()
{
    constexpr auto panel = "##panel";
    if (ImGui::Button("Settings"))
    {
        ImGui::OpenPopup(panel);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
    {
        layout_ = *original_;
        settings_ = defaults_;
        shared_legend_ = true;
        ++generation_;
        initialize();
    }
    if (!ImGui::BeginPopup(panel))
    {
        return;
    }
    if (layout_.size() > 1)
    {
        int pane = selected_ + 1;
        if (ImGui::SliderInt("Pane", &pane, 1, static_cast<int>(layout_.size()), "%d", ImGuiSliderFlags_AlwaysClamp))
        {
            selected_ = pane - 1;
        }
    }
    ImGui::PushID(selected_);
    detail::controls::edit(layout_.panes()[selected_], original_->figures()[selected_], figures_[selected_], layout_,
                           settings_, layout_.shared_legend() ? &layout_.shared_options() : nullptr, shared_legend_);
    ImGui::PopID();
    ImGui::EndPopup();
}
} // namespace plots::implot
