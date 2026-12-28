/** @file
 * Prepare plot resources, apply interaction and draw each pane of a playback session.
 */
#include "backend/legend_corner.h"
#include "detail/flags.h"
#include "detail/throw_if.h"
#include "drawing.h"
#include "playback.h"
#include "theme.h"

#include <imgui.h>
#include <implot.h>
#include <implot3d.h>

#include <format>
#include <ranges>
#include <unordered_map>

namespace plots
{
namespace
{
/** Length of a pane covering a fraction of the layout. Panes and gaps together fill `total`. */
float pane_length(float fraction, float total, float gap)
{
    return fraction * (total + gap) - gap;
}

/** Position of a pane that begins at a fraction of the layout. */
float pane_start(float origin, float fraction, float total, float gap)
{
    return origin + fraction * (total + gap);
}

/// Center visible axes on the current endpoint of the tracked dataset.
void focus_limits(const figure &fig, std::size_t count)
{
    if (!fig.focus())
    {
        return;
    }
    const auto &[index, r] = *fig.focus();
    const auto [x, y, z] = fig.lines()[index]->coordinates();
    const auto i = detail::latest_sample(count, x.size());
    const auto [x0, x1] = detail::around(x[i], r);
    const auto [y0, y1] = detail::around(y[i], r);
    if (fig.spatial())
    {
        const auto [z0, z1] = detail::around(z[i], r);
        ImPlot3D::SetupAxesLimits(x0, x1, y0, y1, z0, z1, ImPlot3DCond_Always);
    }
    else
    {
        ImPlot::SetupAxesLimits(x0, x1, y0, y1, ImPlotCond_Always);
    }
}

/** Start linked views at the union of their data. Explicit limits stay locked. */
std::optional<detail::axis_link> initial_link(const matrix &layout, std::size_t dimension)
{
    limits bounds = detail::empty_range;
    bool log = false;
    for (const auto &fig : layout.figures())
    {
        if (fig.spatial())
        {
            continue;
        }
        const auto &display = dimension ? fig.yaxis() : fig.xaxis();
        if (display.range)
        {
            return detail::axis_link{*display.range, true};
        }
        log = display.scaling == scale::logarithmic;
        detail::extend_bounds(bounds, fig, dimension);
    }
    const auto [lo, hi] = bounds;
    if (lo > hi)
    {
        return std::nullopt;
    }
    if (lo == hi)
    {
        return detail::axis_link{detail::expand_constant(lo, log), false};
    }
    return detail::axis_link{{lo, hi}, false};
}

// BeginPlot has registered the pane as the current ImGui item. Handle input
// before axis setup so the first wheel event can zoom an auto-fitting plot.
/// Apply rotation, zoom and reset input to the hovered spatial pane.
bool setup_camera(const figure &fig, detail::camera &camera, const window &settings)
{
    auto &[angles, manual_zoom] = camera;
    auto &[elevation, azimuth] = angles;
    const auto &io = ImGui::GetIO();
    const bool hovered = ImGui::IsItemHovered();
    const bool keyboard =
        settings.can_rotate() && hovered && !ImGui::IsAnyItemActive() && !io.WantTextInput && !io.NavVisible;
    const bool reset = (keyboard && ImGui::IsKeyPressed(ImGuiKey_R, false)) ||
                       (settings.can_rotate() && hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Right));
    if (reset)
    {
        camera = {fig.initial_view()};
    }
    else
    {
        const auto &[dx, dy] = io.MouseDelta;
        if (settings.can_rotate() && ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Right))
        {
            azimuth += dx;
            elevation += dy;
        }
        if (keyboard)
        {
            constexpr double degrees_per_second = 90;
            const double step = degrees_per_second * io.DeltaTime;
            azimuth += step * (ImGui::IsKeyDown(ImGuiKey_RightArrow) - ImGui::IsKeyDown(ImGuiKey_LeftArrow));
            elevation += step * (ImGui::IsKeyDown(ImGuiKey_UpArrow) - ImGui::IsKeyDown(ImGuiKey_DownArrow));
        }
        const bool zoom = io.MouseWheel != 0 || (ImGui::IsMouseDown(ImGuiMouseButton_Middle) && dy != 0);
        if (hovered && zoom && settings.can_zoom() && !fig.focus())
        {
            manual_zoom = true;
        }
    }
    // Both inputs share these angles. Always prevents a second native rotation.
    elevation = detail::wrap_turn(elevation);
    azimuth = detail::wrap_turn(azimuth);
    ImPlot3D::SetupBoxRotation(elevation, azimuth, false, ImPlot3DCond_Always);
    return reset;
}

/// Translate the figure and window settings into ImPlot3D flags.
int spatial_flags(const figure &fig, const window &settings)
{
    return detail::combine_flags({{true, ImPlot3DFlags_NoLegend},
                                  {fig.equal_scale(), ImPlot3DFlags_Equal},
                                  {!fig.clipped(), ImPlot3DFlags_NoClip},
                                  {!settings.hover, ImPlot3DFlags_NoMouseText},
                                  {!settings.toolbar, ImPlot3DFlags_NoMenus},
                                  {!settings.input, ImPlot3DFlags_NoInputs},
                                  {!settings.rotate, ImPlot3DFlags_NoRotate},
                                  {!settings.pan, ImPlot3DFlags_NoPan},
                                  {!settings.zoom, ImPlot3DFlags_NoZoom}});
}

/// Translate the figure and window settings into ImPlot flags. Clipping is set on each item instead.
int planar_flags(const figure &fig, const window &settings)
{
    return detail::combine_flags({{true, ImPlotFlags_NoLegend},
                                  {fig.equal_scale(), ImPlotFlags_Equal},
                                  {!settings.hover, ImPlotFlags_NoMouseText},
                                  {!settings.toolbar, ImPlotFlags_NoMenus},
                                  {!settings.input, ImPlotFlags_NoInputs},
                                  {!settings.zoom, ImPlotFlags_NoBoxSelect}});
}

/// Configure the native plotting context and return whether drawing may proceed.
bool begin_plot(const figure &fig, ImVec2 size, detail::linked_axes &links, detail::camera &camera,
                const window &settings)
{
    const auto title = fig.title().empty() ? "##figure" : fig.title().c_str();
    bool reset = false;
    if (fig.spatial())
    {
        if (!ImPlot3D::BeginPlot(title, size, spatial_flags(fig, settings)))
        {
            return false;
        }
        const auto [x, y, z] = fig.box_scale();
        ImPlot3D::SetupBoxScale(x, y, z);
        reset = setup_camera(fig, camera, settings);
    }
    else if (!ImPlot::BeginPlot(title, size, planar_flags(fig, settings)))
    {
        return false;
    }
    detail::setup_axes(fig, links, camera.manual_zoom, reset);
    return true;
}

/** Build the full color buffer only on first draw with an active context. */
void prepare_colors(const figure &fig, detail::figure_cache &cache, ImPlotColormap map)
{
    if (!cache.samples.empty())
    {
        return;
    }
    cache.samples.resize(fig.styles().size());
    for (std::size_t i = 0; i < cache.samples.size(); ++i)
    {
        const auto &item = fig.styles()[i];
        const auto *points = item.appearance.points();
        if (!item.mapped && !points)
        {
            continue;
        }
        const point_style empty;
        const auto &samples = points ? *points : empty;
        const auto n = item.arrows ? item.arrows->size() : fig.lines()[i]->x.size();
        auto &buffer = cache.samples[i];
        if (!item.mapped && samples.colors.empty() && samples.opacity.empty())
        {
            continue;
        }
        buffer.reserve(n);
        for (std::size_t j = 0; j < n; ++j)
        {
            auto color = detail::item_color(item.appearance, fig.spatial(), static_cast<int>(i), false);
            if (!samples.colors.empty())
            {
                color = detail::rgba(samples.colors[j]);
            }
            else if (item.mapped && (!item.arrows || item.arrows->drawn(j)))
            {
                const double value = item.mapped->field.values()[j];
                color = ImPlot::SampleColormap(detail::normalize(value, *cache.scale.range, cache.scale.scaling), map);
            }
            color.w = detail::sample_alpha(detail::line_alpha(item.appearance), samples.opacity, j);
            buffer.push_back(ImGui::ColorConvertFloat4ToU32(color));
        }
    }
}

/** Submit strokes before markers so overlaid points stay visible. */
void draw_items(const figure &fig, detail::figure_cache &cache, detail::batch &scratch, detail::viewport rect,
                std::size_t count, bool points)
{
    for (std::size_t index = 0; index < fig.lines().size(); ++index)
    {
        if (cache.hidden[index])
        {
            continue;
        }
        const auto &line = *fig.lines()[index];
        auto *colors = cache.samples[index].empty() ? nullptr : cache.samples[index].data();
        if (const auto &field = fig.styles()[index].arrows)
        {
            if (!points)
            {
                const auto first = field->first(detail::latest_sample(count, field->steps()));
                const int arrows = static_cast<int>(field->count());
                detail::draw_arrows({fig, static_cast<int>(index), arrows, colors, rect}, *field, first, scratch);
            }
            continue;
        }
        const int n = static_cast<int>(count ? count : line.x.size());
        const detail::drawing item{fig, static_cast<int>(index), n, colors, rect};
        if (points)
        {
            detail::draw_markers(item, scratch);
        }
        else
        {
            detail::draw_stroke(item, scratch);
        }
    }
}

/// Draw the scale of the mapped colors, using the figure's number format.
void draw_colorbar(const figure &fig, const std::string &label, limits range, ImVec2 size, ImPlotColormap map)
{
    const auto [lo, hi] = range;
    const auto numbers = fig.color_format();
    /* ImPlot takes a printf format, such as "%.3e". */
    const auto format = std::format("%.{}{}", numbers.precision, numbers.specifier());
    ImGui::PushID("colorbar");
    if (fig.log_colors())
    {
        detail::log_bar(label, lo, hi, size, map, format.c_str());
    }
    else
    {
        ImPlot::ColormapScale(label.c_str(), lo, hi, size, format.c_str(), 0, map);
    }
    ImGui::PopID();
}

/// Submit a single pane and return its plot rectangle in screen coordinates.
detail::viewport draw_figure(const figure &fig, detail::figure_cache &cache, detail::batch &scratch,
                             detail::linked_axes &links, ImVec2 size, double elapsed, const window &settings)
{
    const auto map = detail::colormap_id(fig.colormap(), fig.reversed());
    prepare_colors(fig, cache, map);
    const auto [width, height] = size;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    constexpr float bar_size = 8; /* Width of a colorbar and its numbers, in font sizes. */
    const float bar_width = bar_size * ImGui::GetFontSize();
    const bool bar = fig.has_colorbar() && cache.scale.range && width > 2 * bar_width + spacing;
    const float plot_width = bar ? width - bar_width - spacing : width;
    detail::viewport rect{};
    ImGui::BeginGroup();
    if (begin_plot(fig, {plot_width, height}, links, cache.orientation, settings))
    {
        const auto count = fig.times().empty() ? 0 : fig.visible(elapsed / fig.duration());
        focus_limits(fig, count);
        rect = fig.spatial() ? detail::viewport{ImPlot3D::GetPlotRectPos(), ImPlot3D::GetPlotRectSize()}
                             : detail::viewport{ImPlot::GetPlotPos(), ImPlot::GetPlotSize()};
        if (!fig.guides().empty())
        {
            detail::draw_guides(fig, cache, rect, count);
        }
        draw_items(fig, cache, scratch, rect, count, false);
        draw_items(fig, cache, scratch, rect, count, true);
        if (settings.can_hover())
        {
            detail::draw_overlay(fig, cache, rect, count);
        }
        // Project with the live axes, then overlay after ImPlot3D flushes its sorted geometry.
        if (!fig.annotations().empty())
        {
            detail::project_notes(fig, count, elapsed, cache.labels);
        }
        if (fig.spatial())
        {
            ImPlot3D::EndPlot();
        }
        else
        {
            ImPlot::EndPlot();
        }
        if (!cache.labels.empty())
        {
            detail::draw_notes(fig, rect, cache.labels);
        }
        if (bar)
        {
            ImGui::SameLine();
            draw_colorbar(fig, cache.scale.label, *cache.scale.range, {bar_width, height}, map);
        }
    }
    ImGui::EndGroup();
    return rect;
}

/// Leave out the controls, because those of the session already cover the inset.
window inset_settings(window settings)
{
    settings.playback = false;
    settings.toolbar = false;
    return settings;
}
} // namespace

namespace implot
{
/// Own the layout and initialize per-pane state for one playback session.
playback::playback(matrix layout, window settings)
    : layout_(std::move(layout)), settings_(settings), defaults_(settings)
{
    settings_.theme.validate();
    if (settings_.toolbar)
    {
        original_ = layout_;
    }
    initialize();
}

/// Prepare per-pane caches, shared navigation and legend membership.
void playback::initialize()
{
    detail::throw_if(!layout_.size(), "Add a figure before displaying a matrix");
    figures_.clear();
    legends_.clear();
    insets_.clear();
    links_ = {};
    auto &[x_link, y_link] = links_;
    if (layout_.shares_x())
    {
        x_link = initial_link(layout_, 0);
    }
    if (layout_.shares_y())
    {
        y_link = initial_link(layout_, 1);
    }

    const bool shared = layout_.shared_legend();
    legends_.resize(shared ? 1 : layout_.size());
    std::unordered_map<std::string_view, std::size_t> labels;
    for (auto &fig : layout_.panes())
    {
        detail::check_capacity(fig);
        fig.apply_cycle(settings_.theme);
        const auto pane = figures_.size();
        duration_ = std::max(duration_, fig.duration());
        const auto total = fig.lines().size() + fig.guides().size();
        figures_.push_back(
            {fig.color_axis(), {}, std::vector<bool>(total), {fig.initial_view()}, {}, detail::data_bounds(fig)});
        auto &insets = insets_.emplace_back();
        for (const auto &inset : fig.insets())
        {
            insets.emplace_back(matrix(1, 1, {*inset.content}), inset_settings(settings_));
            duration_ = std::max(duration_, insets.back().duration_);
        }
        auto &rows = legends_[shared ? 0 : pane];
        for (std::size_t i = 0; i < total; ++i)
        {
            const auto label = detail::entry_name(fig, i);
            if (label.empty())
            {
                continue;
            }
            auto row = rows.size();
            if (shared)
            {
                const auto [position, inserted] = labels.try_emplace(label, rows.size());
                const auto &[key, index] = *position;
                row = index;
            }
            if (row == rows.size())
            {
                rows.emplace_back();
            }
            rows[row].emplace_back(pane, i);
        }
    }
}

/// Draw the play button and time slider when enabled, then move the clock by one frame.
void playback::advance()
{
    if (settings_.playback)
    {
        if (ImGui::Button(playing_ ? "Pause" : "Play"))
        {
            if (elapsed_ >= duration_)
            {
                elapsed_ = 0;
            }
            playing_ = !playing_;
        }
        ImGui::SameLine();
        constexpr double start = 0;
        if (ImGui::SliderScalar("Playback", ImGuiDataType_Double, &elapsed_, &start, &duration_, "%.2f s",
                                ImGuiSliderFlags_AlwaysClamp))
        {
            playing_ = false;
        }
    }
    if (playing_)
    {
        elapsed_ = std::min(duration_, elapsed_ + ImGui::GetIO().DeltaTime);
        playing_ = elapsed_ < duration_;
    }
}

/// Draw one inset with the clock and the settings of this session.
void playback::draw_inset(playback &inset, bool transparent) const
{
    inset.settings_ = inset_settings(settings_);
    inset.playing_ = false;
    inset.elapsed_ = elapsed_;
    inset.draw(transparent);
}

/// Submit one frame to the active host context and optionally omit background fills.
void playback::draw(bool transparent)
{
    ImGui::PushID(this);
    detail::theme_scope theme(settings_, transparent);
    ImGui::BeginDisabled(!settings_.input);
    if (settings_.toolbar)
    {
        toolbar();
    }
    ImGui::PushID(static_cast<int>(generation_));
    if (duration_ > 0)
    {
        advance();
    }

    const auto origin = ImGui::GetCursorScreenPos();
    const auto [left, top] = origin;
    const auto size = ImGui::GetContentRegionAvail();
    const auto [width, height] = size;
    const auto [gap_x, gap_y] = ImGui::GetStyle().ItemSpacing;
    const float dx = layout_.spacing().value_or(gap_x);
    const float dy = layout_.spacing().value_or(gap_y);
    const auto &[x_link, y_link] = links_;
    const bool align_x = x_link && layout_.columns() == 1;
    const bool align_y = y_link && layout_.rows() == 1;
    const bool aligned = (align_x || align_y) && ImPlot::BeginAlignedPlots("##axes", align_x);
    std::vector<detail::viewport> plots(layout_.size());
    for (std::size_t i = 0; i < layout_.size(); ++i)
    {
        const auto &fig = layout_.figures()[i];
        const auto [x, y, w, h] = layout_.placement(i);
        const float pane_width = pane_length(w, width, dx);
        const float pane_height = pane_length(h, height, dy);
        if (pane_width < 1 || pane_height < 1)
        {
            continue;
        }
        ImGui::SetCursorScreenPos({pane_start(left, x, width, dx), pane_start(top, y, height, dy)});
        ImGui::PushID(static_cast<int>(i));
        const auto rect =
            draw_figure(fig, figures_[i], scratch_, links_, {pane_width, pane_height}, elapsed_, settings_);
        if (!layout_.shared_legend() && fig.legend_visible())
        {
            auto options = fig.legend_options();
            detail::draw_legend(layout_, figures_, legends_[i], rect, options.position(detail::legend_corner(fig)),
                                settings_.theme);
        }
        plots[i] = rect;
        ImGui::PopID();
    }
    if (aligned)
    {
        ImPlot::EndAlignedPlots();
    }
    /* Insets come last, because the alignment above would also move their axes. */
    for (std::size_t i = 0; i < layout_.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        for (const auto &[target, inset] : std::views::zip(layout_.figures()[i].insets(), insets_[i]))
        {
            const auto &[corner, share] = target.options;
            const auto &[plot_width, plot_height] = plots[i].size;
            const ImVec2 length{plot_width * float(share), plot_height * float(share)};
            if (length.x < 1 || length.y < 1)
            {
                continue;
            }
            const auto [place, extent] = detail::corner_box(plots[i], length, settings_.theme.padding, corner);
            ImGui::SetCursorScreenPos(place);
            ImGui::PushID(&inset);
            /* A window of its own keeps the mouse away from the plot below. */
            if (ImGui::BeginChild("inset", extent, ImGuiChildFlags_None,
                                  ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                      ImGuiWindowFlags_NoScrollWithMouse))
            {
                draw_inset(inset, transparent);
            }
            ImGui::EndChild();
            ImGui::PopID();
        }
        ImGui::PopID();
    }
    if (layout_.shared_legend() && shared_legend_)
    {
        detail::draw_legend(layout_, figures_, legends_.front(), {origin, size}, layout_.legend_options(),
                            settings_.theme);
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy({std::max(0.f, width), std::max(0.f, height)});
    ImGui::EndDisabled();
    ImGui::PopID();
    ImGui::PopID();
}
} // namespace implot
} // namespace plots
