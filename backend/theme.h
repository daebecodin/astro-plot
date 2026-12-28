/** @file
 * Scope plot colors, spacing and input settings to a single embedded drawing pass.
 */
#pragma once
#include "colors.h"

namespace plots::detail
{
/** Scope host and backend styles to one draw, including the 2D input map. */
class theme_scope
{
  public:
    /// Apply theme and input changes for one drawing pass.
    explicit theme_scope(const config &settings, bool transparent)
    {
        const auto &colors = settings.colors();
        const auto gui = [&](ImGuiCol id, rgb color) {
            ImGui::PushStyleColor(id, rgba(color));
            ++gui_count_;
        };
        gui(ImGuiCol_Text, colors.text);
        gui(ImGuiCol_WindowBg, colors.window);
        gui(ImGuiCol_FrameBg, colors.frame);
        gui(ImGuiCol_PopupBg, colors.tooltip);
        gui(ImGuiCol_Border, colors.legend_border);
        gui(ImGuiCol_Button, colors.button);
        gui(ImGuiCol_ButtonHovered, colors.accent);
        gui(ImGuiCol_SliderGrab, colors.accent);
        gui(ImGuiCol_CheckMark, colors.accent);
        gui(ImGuiCol_Header, colors.button);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, colors.rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {colors.spacing, colors.spacing});
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, colors.thickness);
        const auto both = [&](ImPlotCol id, ImPlot3DCol space, rgb color) {
            const bool background = id == ImPlotCol_FrameBg || id == ImPlotCol_PlotBg;
            const auto value = transparent && background ? ImVec4(0, 0, 0, 0) : rgba(color);
            ImPlot::PushStyleColor(id, value);
            if (spatial_)
            {
                ImPlot3D::PushStyleColor(space, value);
            }
            ++plot_count_;
        };
        both(ImPlotCol_FrameBg, ImPlot3DCol_FrameBg, colors.frame);
        both(ImPlotCol_PlotBg, ImPlot3DCol_PlotBg, colors.plot);
        both(ImPlotCol_PlotBorder, ImPlot3DCol_PlotBorder, colors.border);
        both(ImPlotCol_TitleText, ImPlot3DCol_TitleText, colors.title);
        both(ImPlotCol_InlayText, ImPlot3DCol_InlayText, colors.text);
        both(ImPlotCol_AxisGrid, ImPlot3DCol_AxisGrid, colors.grid);
        both(ImPlotCol_AxisText, ImPlot3DCol_AxisText, colors.axis);
        both(ImPlotCol_AxisTick, ImPlot3DCol_AxisTick, colors.ticks);
        ImPlot::PushStyleColor(ImPlotCol_Selection, rgba(colors.selection));
        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2{colors.padding, colors.padding});
        ImPlot::PushStyleVar(ImPlotStyleVar_PlotBorderSize, colors.thickness);
        if (spatial_)
        {
            ImPlot3D::PushStyleVar(ImPlot3DStyleVar_PlotPadding, ImVec2{colors.padding, colors.padding});
        }
        auto &map = ImPlot::GetInputMap();
        // ImPlot indexes its pan button even when disabled. Require a modifier
        // outside ImGui's mask instead of supplying an invalid button index.
        if (!settings.can_pan())
        {
            map.PanMod = ImGuiMod_Mask_ + 1;
        }
        if (!settings.can_zoom())
        {
            map.ZoomRate = 0;
        }
    }

    /// Restore host styles and input settings in reverse order.
    ~theme_scope()
    {
        ImPlot::GetInputMap() = previous_;
        ImPlot::PopStyleVar(2);
        ImPlot::PopStyleColor(plot_count_ + 1);
        if (spatial_)
        {
            ImPlot3D::PopStyleVar();
            ImPlot3D::PopStyleColor(plot_count_);
        }
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(gui_count_);
    }

    /// Prevent duplicate restoration of the host style stack.
    theme_scope(const theme_scope &) = delete;
    /// Prevent duplicate restoration of the host style stack.
    theme_scope &operator=(const theme_scope &) = delete;

  private:
    ImPlotInputMap previous_{ImPlot::GetInputMap()};
    bool spatial_{ImPlot3D::GetCurrentContext() != nullptr};
    int gui_count_{}, plot_count_{};
};
} // namespace plots::detail
