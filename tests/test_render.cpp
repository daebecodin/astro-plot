/** @file
 * Exercise headless ImGui rendering, camera interaction and embedded context isolation.
 */
#include "backend/colors.h"
#include "backend/drawing.h"
#include "plots/implot.h"
#include <array>
#include <concepts>
#include <gtest/gtest.h>
#include <imgui.h>
#include <implot.h>
#include <implot3d.h>
#include <limits>
#include <numbers>
#include <utility>

namespace
{
/// Compare the rendered color channels with the expected style.
void expect_color(const ImVec4 &actual, plots::rgb expected, float opacity)
{
    const auto &[r, g, b, alpha] = actual;
    const auto &[red, green, blue] = expected;
    EXPECT_FLOAT_EQ(r, red / 255.f);
    EXPECT_FLOAT_EQ(g, green / 255.f);
    EXPECT_FLOAT_EQ(b, blue / 255.f);
    EXPECT_FLOAT_EQ(alpha, opacity);
}
} // namespace

TEST(Render, MixedGridResizesAndReopens)
{
    const double t[]{0, .1, 1}, x[]{1, 2, 3}, y[]{-1, 3, 1};
    const plots::series time("Time", t, "s");
    const plots::series first("First", x, "m"), second("Second", y, "m");
    const auto reference = plots::style()
                               .width(2)
                               .opacity(.5f)
                               .pattern(plots::pattern::dashed)
                               .marker(plots::marker::down, 5)
                               .marker_color(plots::rgb(203, 85, 21));
    auto a = plots::figure::xy()
                 .line(time, plots::group("Position", {first, second}))
                 .color(plots::rgb(19, 103, 211))
                 .style(reference)
                 .scatter("samples", t, x)
                 .color_by(time)
                 .colorbar()
                 .style(plots::style().opacity(.5f))
                 .animate(time)
                 .ylim(-2, 4);
    auto c = plots::figure::xy()
                 .line("Positive", x, x, plots::style().pattern(plots::pattern::dotted))
                 .color_by(time)
                 .colormap(plots::coolwarm)
                 .loglog()
                 .xlim(.1, 10);
    auto d = plots::figure::xyz()
                 .line("Height", t, y, x, plots::style().pattern(plots::pattern::dashdotdot))
                 .color_by(time)
                 .colormap(plots::inferno)
                 .colorbar()
                 .scatter("Cloud", t, y, x)
                 .style(plots::style().marker(plots::marker::left, 5))
                 .color(plots::rgb(211, 103, 19))
                 .zlabel("Height")
                 .logz()
                 .fit();
    auto b = plots::figure::xyz()
                 .line("b", x, y, t, plots::style().pattern(plots::pattern::dashdot))
                 .color_by(time)
                 .colormap(plots::magma)
                 .animate(t)
                 .focus("b", 2)
                 .equal();
    for (int pass = 0; pass < 2; ++pass)
    {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        ImGui::GetIO().Fonts->AddFontDefaultVector();
        unsigned char *pixels;
        int w, h;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);

        plots::playback view(plots::matrix(2, 2, {a, b, c, d}));
        for (float width : {900.f, 720.f, 1100.f})
        {
            io.DisplaySize = {width, 480};
            io.DeltaTime = 1.f;
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("Test");
            view.draw();
            ImGui::End();
            ImGui::Render();
            EXPECT_GT(ImGui::GetDrawData()->TotalVtxCount, 100);
            if (width == 1100.f)
            {
                const auto contains = [](ImU32 target) {
                    for (const auto *list : ImGui::GetDrawData()->CmdLists)
                    {
                        for (const auto &vertex : list->VtxBuffer)
                        {
                            if (vertex.col == target)
                            {
                                return true;
                            }
                        }
                    }
                    return false;
                };
                EXPECT_TRUE(contains(IM_COL32(19, 103, 211, 128)));
                EXPECT_TRUE(contains(IM_COL32(203, 85, 21, 128)));
                EXPECT_TRUE(contains(IM_COL32(211, 103, 19, 255)));
                auto sample = ImPlot::SampleColormap(.1f, ImPlotColormap_Viridis);
                sample.w = .5f;
                EXPECT_TRUE(contains(ImGui::ColorConvertFloat4ToU32(sample)));
                // The 3D endpoint at t = 0.1 uses its own scalar, not the first sample.
                EXPECT_TRUE(contains(ImGui::ColorConvertFloat4ToU32(
                    ImPlot::SampleColormap(.1f, ImPlot::GetColormapIndex("plots.magma")))));
            }
        }
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
}

TEST(Render, StyleSpecificationsForBothDimensions)
{
    const auto appearance = plots::style()
                                .color(plots::red)
                                .width(3)
                                .opacity(.5f)
                                .marker(plots::marker::asterisk, 6)
                                .marker_color(plots::blue);
    const auto flat = plots::detail::specification<ImPlotSpec>(appearance, nullptr, true, 0);
    const auto spatial = plots::detail::specification<ImPlot3DSpec>(appearance, nullptr, true, 0);
    EXPECT_EQ(flat.Marker, ImPlotMarker_Asterisk);
    EXPECT_EQ(spatial.Marker, ImPlot3DMarker_Asterisk);
    EXPECT_EQ(flat.LineWeight, 3);
    EXPECT_EQ(spatial.LineWeight, 3);
    EXPECT_EQ(flat.MarkerSize, 6);
    EXPECT_EQ(spatial.MarkerSize, 6);
    expect_color(flat.MarkerFillColor, plots::blue, .5f);
    expect_color(spatial.MarkerLineColor, plots::blue, .5f);
    expect_color(flat.LineColor, plots::red, .5f);
    expect_color(spatial.MarkerFillColor, plots::blue, .5f);
}

TEST(Render, MarkerSelectionAndLegendToggle)
{
    using namespace plots;
    const double x[]{1, 2, 3, 4, 5}, y[]{2, 2, 2, 2, 2};
    const auto symbols = style()
                             .marker(marker::star, 6)
                             .marker_every(2)
                             .marker_offset(1)
                             .marker_fill(rgb(173, 31, 57))
                             .marker_edge(rgb(35, 201, 71))
                             .marker_opacity(.5f);
    const auto fig = figure::xy().scatter("Stars", x, y, symbols).xlim(0, 6).ylim(0, 4);
    playback view(matrix(1, 1, {fig}));
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {640, 400};
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    ImVec2 legend{};
    const auto &[legend_x, legend_y] = legend;
    const auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Stars", nullptr, ImGuiWindowFlags_NoDecoration);
        view.draw();
        ImGui::End();
        ImGui::Render();
        int groups = 0;
        bool found_edge = false;
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                if (vertex.col == IM_COL32(35, 201, 71, 128))
                {
                    found_edge = true;
                }
                if (vertex.col != IM_COL32(173, 31, 57, 128))
                {
                    continue;
                }
                const auto &[px, py] = vertex.pos;
                if (py < 100)
                {
                    legend = vertex.pos;
                }
                else if (px > 210 && px < 270)
                {
                    groups |= 1;
                }
                else if (px > 390 && px < 460)
                {
                    groups |= 2;
                }
                else
                {
                    groups |= 4;
                }
            }
        }
        EXPECT_TRUE(found_edge);
        return groups;
    };
    frame();
    EXPECT_EQ(frame(), 3);
    EXPECT_GT(legend_x, 0);
    for (int expected : {0, 3})
    {
        io.AddMousePosEvent(legend_x, legend_y);
        frame();
        io.AddMouseButtonEvent(0, true);
        frame();
        io.AddMouseButtonEvent(0, false);
        frame();
        EXPECT_EQ(frame(), expected);
    }
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Render, MarkerOverridesAndAutomaticEndpointColor)
{
    using namespace plots;
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();
    const auto check = []<class Spec>() {
        const auto line = detail::specification<Spec>({}, nullptr, false, 2);
        const auto point = detail::specification<Spec>({}, nullptr, true, 2);
        EXPECT_EQ(ImGui::ColorConvertFloat4ToU32(line.LineColor),
                  ImGui::ColorConvertFloat4ToU32(point.MarkerFillColor));
        const auto custom = style()
                                .color(rgb(21, 38, 69))
                                .width(3)
                                .marker_width(1.5f)
                                .marker_fill(white)
                                .marker_edge(blue)
                                .marker_opacity(.5f);
        const auto shaped = detail::specification<Spec>(custom, nullptr, true, 0);
        EXPECT_EQ(shaped.LineWeight, 1.5f);
        expect_color(shaped.MarkerLineColor, blue, .5f);
        expect_color(shaped.MarkerFillColor, white, .5f);
        auto outline = custom;
        outline.hollow();
        const auto hollow = detail::specification<Spec>(outline, nullptr, true, 0);
        EXPECT_EQ(hollow.FillAlpha, 0);
    };
    check.operator()<ImPlotSpec>();
    check.operator()<ImPlot3DSpec>();
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Render, ExtendedMarkersFollowDepthAndClipInThreeDimensions)
{
    using namespace plots;
    ImGui::CreateContext();
    ImPlot3D::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {640, 480};
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    // All three project to the same pixel. Only two are inside the plot box.
    const double x[]{0, 0, 0}, y[]{0, 0, 0}, z[]{.5, -.5, 2};
    constexpr ImU32 front = IM_COL32(201, 37, 48, 255);
    constexpr ImU32 back = IM_COL32(21, 120, 219, 255);
    constexpr ImU32 clipped = IM_COL32(41, 155, 71, 255);
    ImU32 colors[]{front, back, clipped};
    detail::batch scratch;
    for (auto shape : {marker::star, marker::pentagon, marker::hexagon, marker::vertical, marker::horizontal})
    {
        SCOPED_TRACE(std::to_underlying(shape));
        const auto fig = figure::xyz().scatter("Depth", x, y, z, style().marker(shape, 8));
        for (bool reverse : {false, true})
        {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("Depth test");
            if (ImPlot3D::BeginPlot("Depth", {-1, -1}, ImPlot3DFlags_NoLegend))
            {
                const auto rotation = reverse ? ImPlot3DQuat(1, 0, 0, 0) : ImPlot3DQuat();
                ImPlot3D::SetupBoxRotation(rotation, false, ImPlot3DCond_Always);
                ImPlot3D::SetupAxesLimits(-1, 1, -1, 1, -1, 1, ImPlot3DCond_Always);
                const detail::viewport rect{ImPlot3D::GetPlotRectPos(), ImPlot3D::GetPlotRectSize()};
                detail::draw_markers({fig, 0, 3, colors, rect}, scratch);
                ImPlot3D::EndPlot();
            }
            ImGui::End();
            ImGui::Render();

            // Native sorting reorders indices, leaving vertex insertion order intact.
            std::vector<ImU32> runs;
            for (const auto *list : ImGui::GetDrawData()->CmdLists)
            {
                for (const auto index : list->IdxBuffer)
                {
                    const auto color = list->VtxBuffer[index].col;
                    if (color != front && color != back && color != clipped)
                    {
                        continue;
                    }
                    if (runs.empty() || runs.back() != color)
                    {
                        runs.push_back(color);
                    }
                }
            }
            const std::vector<ImU32> expected{reverse ? front : back, reverse ? back : front};
            EXPECT_EQ(runs, expected);
        }
    }
    ImPlot3D::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Matrix, StackedPlotsShareZoomAndLegend)
{
    using namespace plots;
    const double x[]{0, 1, 2}, y[]{0, 1, 0};
    const auto ink = style().marker(marker::star, 5).color(rgb(173, 41, 77));
    const auto a = figure::xy().scatter("A", x, y, ink).ylim(0, 2);
    auto layout = matrix({{a}, {a}}).sharex().legend().spacing(4);
    playback view(layout);
    ImGui::CreateContext();
    ImPlot::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {640, 500};
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    ImVec2 legend{};
    const auto &[legend_x, legend_y] = legend;
    const auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Shared", nullptr, ImGuiWindowFlags_NoDecoration);
        view.draw();
        ImGui::End();
        ImGui::Render();
        std::array<float, 2> centers{};
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                if (vertex.col != IM_COL32(173, 41, 77, 255))
                {
                    continue;
                }
                const auto &[px, py] = vertex.pos;
                if (py < 60)
                {
                    legend = vertex.pos;
                }
                else if (px > 150 && px < 500)
                {
                    auto &center = centers[py > 250];
                    center = std::max(center, px);
                }
            }
        }
        return centers;
    };
    frame();
    io.AddMousePosEvent(210, 120);
    const auto [top_before, bottom_before] = frame();
    io.AddMouseWheelEvent(0, 1);
    frame();
    const auto [top_after, bottom_after] = frame();
    EXPECT_GT(top_before, 0);
    EXPECT_GT(top_after, top_before);
    EXPECT_NEAR(top_after, bottom_after, 1);
    io.AddMousePosEvent(legend_x, legend_y);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    EXPECT_EQ(frame(), (std::array<float, 2>{}));
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Render, IndependentCamerasDuringPlayback)
{
    using namespace plots;
    const double t[]{0, .001, 1}, bounds[]{-1, 1, 1}, x[]{.6, .6, .6}, y[]{.2, .2, .2};
    const auto fig = figure::xyz({.elevation = 30, .azimuth = 45})
                         .scatter("Bounds", bounds, bounds, bounds)
                         .scatter("Probe", x, y, y)
                         .color(rgb(171, 31, 57))
                         .animate(t, 5);
    playback player(matrix(1, 2, {fig, fig}));
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {960, 480};
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    // Track the projected probe in each pane, excluding the legend.
    const auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Cameras", nullptr, ImGuiWindowFlags_NoDecoration);
        player.draw();
        ImGui::End();
        ImGui::Render();
        std::array<float, 2> positions{};
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                const auto &[px, py] = vertex.pos;
                if (vertex.col != IM_COL32(171, 31, 57, 255) || py < 100)
                {
                    continue;
                }
                auto &right_edge = positions[px >= 480];
                right_edge = std::max(right_edge, px);
            }
        }
        return positions;
    };
    io.AddMousePosEvent(215, 220);
    frame();
    frame();
    const auto [start, other] = frame();
    EXPECT_GT(start, 0);
    EXPECT_GT(other, 480);
    io.AddMouseButtonEvent(1, true);
    frame();
    io.AddMousePosEvent(245, 220);
    frame();
    io.AddMouseButtonEvent(1, false);
    const auto [dragged, adjacent] = frame();
    EXPECT_NE(dragged, start);
    EXPECT_EQ(adjacent, other);
    io.AddKeyEvent(ImGuiKey_RightArrow, true);
    const auto [turned, unchanged] = frame();
    EXPECT_LT(turned, dragged);
    EXPECT_EQ(unchanged, other);
    const auto [held, still] = frame();
    EXPECT_LT(held, turned);
    EXPECT_EQ(still, other);
    io.AddKeyEvent(ImGuiKey_RightArrow, false);
    frame();
    io.AddMouseWheelEvent(0, -1);
    frame();
    const auto [zoomed, neighbor] = frame();
    EXPECT_NE(zoomed, held);
    EXPECT_EQ(neighbor, other);
    const auto [persistent, stable] = frame();
    EXPECT_EQ(persistent, zoomed);
    EXPECT_EQ(stable, other);
    io.AddKeyEvent(ImGuiKey_R, true);
    frame();
    io.AddKeyEvent(ImGuiKey_R, false);
    const auto [restored, untouched] = frame();
    EXPECT_NEAR(restored, start, .01f);
    EXPECT_EQ(untouched, other);
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Render, TimedAnnotationsInBothDimensions)
{
    using namespace plots;
    const double t[]{-1, 0, 1};
    const auto style = text_style()
                           .size(14)
                           .color(rgb(17, 31, 51))
                           .background(rgb(24, 63, 89))
                           .border(rgb(46, 19, 78))
                           .opacity(.5f)
                           .offset(15, -20)
                           .arrow();
    const auto a = figure::xy()
                       .line("A", t, t)
                       .xlim(-1, 1)
                       .ylim(-1, 1)
                       .annotate(annotation(0, 0, "Event", style).from(0))
                       .animate(t, 4);
    const auto b = figure::xyz()
                       .line("B", t, t, t)
                       .xlim(-1, 1)
                       .ylim(-1, 1)
                       .zlim(-1, 1)
                       .annotate(annotation(0, 0, 0, "Event", style).until(0))
                       .animate(t, 4);
    playback player(matrix(1, 2, {a, b}), {.playback = true});
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {960, 480};
    io.DeltaTime = 1;
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    for (int second = 1; second <= 3; ++second)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Events", nullptr, ImGuiWindowFlags_NoDecoration);
        player.draw();
        ImGui::End();
        ImGui::Render();
        std::array<int, 2> panes{};
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                const auto &[x, y] = vertex.pos;
                auto &flags = panes[x >= 480];
                if (vertex.col == IM_COL32(17, 31, 51, 128))
                {
                    flags |= y < 230 ? 1 : 2;
                }
                if (vertex.col == IM_COL32(24, 63, 89, 128))
                {
                    flags |= 4;
                }
                if (vertex.col == IM_COL32(46, 19, 78, 128))
                {
                    flags |= 8;
                }
            }
        }
        const auto &[flat, spatial] = panes;
        EXPECT_EQ(flat, second >= 2 ? 15 : 0);
        EXPECT_EQ(spatial, second <= 2 ? 15 : 0);
    }
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Render, ResearchSessionAndSharedPresentation)
{
    using namespace plots;
    const double x[]{-1, 0, 1}, y[]{1, 10, 100};
    const auto points = point_style{
        .fills = {red, green, blue}, .edges = {white, white, white}, .sizes = {3, 5, 7}, .opacity = {1, .5f, 1}};
    const auto ref = hline(10, "Ten", style().color(rgb(137, 73, 51)).pattern(pattern::dashed)).legend();
    const auto a = figure::xy()
                       .scatter(scatter("A", x, y).points(points))
                       .symlogx()
                       .logy()
                       .xlim(-2, 2)
                       .ylim(.1, 200)
                       .xticks({-1, 0, 1}, {"L", "C", "R"})
                       .hline(ref)
                       .vline(0)
                       .color_by(series("Scalar", y))
                       .colormap(turbo, true)
                       .logcolor()
                       .colorbar(format::scientific, 2)
                       .annotate(1, 100, "Rotated", text_style().angle(30));
    const auto b = figure::xyz()
                       .scatter(scatter("B", x, y, x).points(points))
                       .xlim(-2, 2)
                       .ylim(0, 110)
                       .zlim(-2, 2)
                       .box_scale(1, .7, 1)
                       .symlogz()
                       .invertx()
                       .xyplane(0, style().color(rgb(19, 61, 93)).opacity(.5f))
                       .zformat(format::scientific, 2)
                       .yticks({0, 50, 100})
                       .xzplane(10)
                       .yzplane(0);
    const auto layout = matrix(1, 2, {a, b}).legend(legend().horizontal().position(position::bottom));
    playback session(layout, {.interface = true, .pan = false, .zoom = false});
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {1100, 520};
    io.Fonts->AddFontDefaultVector();
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    const auto original = ImGui::GetColorU32(ImGuiCol_Text);
    const auto pan = ImPlot::GetInputMap().PanMod;
    const auto zoom = ImPlot::GetInputMap().ZoomRate;
    for (int i = 0; i < int(palette_names.size()); ++i)
    {
        const auto map = static_cast<palette>(i);
        EXPECT_GE(detail::colormap_id(map, true), 0);
        /* Plotly reads our own list of colors, which must agree with the palettes inside ImPlot. */
        const auto colors = detail::palette_stops(map);
        ASSERT_EQ(ImPlot::GetColormapSize(detail::colormap_id(map)), std::ssize(colors)) << palette_names[i];
        for (int j = 0; j < std::ssize(colors); ++j)
        {
            const auto color = ImPlot::GetColormapColor(j, detail::colormap_id(map));
            EXPECT_EQ(ImGui::ColorConvertFloat4ToU32(color), detail::packed(detail::from_hex(colors[j])))
                << palette_names[i];
        }
    }
    const auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Research", nullptr, ImGuiWindowFlags_NoDecoration);
        session.draw();
        ImGui::End();
        ImGui::Render();
        EXPECT_EQ(original, ImGui::GetColorU32(ImGuiCol_Text));
        EXPECT_EQ(pan, ImPlot::GetInputMap().PanMod);
        EXPECT_EQ(zoom, ImPlot::GetInputMap().ZoomRate);
    };
    io.AddMousePosEvent(120, 210);
    frame();
    frame();
    int found = 0;
    for (const auto *list : ImGui::GetDrawData()->CmdLists)
    {
        for (const auto &vertex : list->VtxBuffer)
        {
            const auto &[px, py] = vertex.pos;
            if (vertex.col == IM_COL32(137, 73, 51, 255) && py < 400)
            {
                found |= 1;
            }
            if (vertex.col == IM_COL32(0, 255, 0, 128))
            {
                found |= px < 550 ? 2 : 4;
            }
            if (vertex.col == IM_COL32(96, 171, 240, 255))
            {
                found |= 8;
            }
            if (vertex.col == IM_COL32(19, 61, 93, 128))
            {
                found |= 16;
            }
        }
    }
    EXPECT_EQ(found, 31);
    io.AddMousePosEvent(30, 15);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    frame();
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

TEST(Display, FluentAndExplicitSettingsUseOneConfiguration)
{
    constexpr double x[]{0, 1};
    auto fig = plots::figure::xy().line("Test", x, x);
    auto window = fig.interface();
    EXPECT_TRUE(window.settings().panel());
    EXPECT_TRUE(window.settings().controls());
    EXPECT_TRUE(window.settings().tooltip());
    window.overlay(false).playback(false);
    EXPECT_FALSE(window.settings().controls());
    EXPECT_FALSE(window.settings().tooltip());
    auto plain = plots::display(fig);
    EXPECT_FALSE(plain.settings().panel());
}

/**
 * Named and const plots keep their contents after being displayed. Temporaries hand them over.
 * Each check takes a function that displays its argument, so interface() and show() share them.
 */
void check_callers(auto open)
{
    constexpr double x[]{0, 1};
    const auto make = [&] { return plots::figure::xy().line("Test", x, x); };

    auto builder = make();
    static_assert(std::same_as<decltype(builder), plots::figure::builder<2>>);
    open(builder);
    open(std::as_const(builder));
    EXPECT_EQ(builder.lines().size(), 1u);
    /* A const object cannot be moved from, even when it is cast to a temporary. */
    open(std::move(std::as_const(builder)));
    EXPECT_EQ(builder.lines().size(), 1u);

    plots::figure fig = builder;
    open(fig);
    open(std::as_const(fig));
    EXPECT_EQ(fig.lines().size(), 1u);

    plots::matrix grid({fig, fig});
    open(grid);
    open(std::as_const(grid));
    EXPECT_EQ(grid.size(), 2u);

    /* Moving a builder hands over its figure part, just as moving the figure does. */
    open(std::move(builder));
    EXPECT_TRUE(builder.lines().empty());
    open(std::move(fig));
    EXPECT_TRUE(fig.lines().empty());
    open(std::move(grid));
    EXPECT_EQ(grid.size(), 0u);

    open(make());
    open(plots::figure::xyz().line("Path", x, x, x));
    open(plots::matrix({make(), make()}));
}

TEST(Display, InterfaceKeepsNamedPlotsAndMovesTemporaries)
{
    check_callers([](auto &&plot) {
        const auto window = std::forward<decltype(plot)>(plot).interface();
        static_assert(std::same_as<decltype(window), const plots::display>);
        EXPECT_TRUE(window.settings().panel());
    });
}

/// The CRTP base can still be named, and an address needs the kind of object it is called on.
TEST(Display, BaseNameAndAddressesStayUsable)
{
    static_assert(std::derived_from<plots::figure, plots::detail::displayable<plots::figure>>);
    static_assert(std::derived_from<plots::matrix, plots::detail::displayable<plots::matrix>>);
    constexpr double x[]{0, 1};
    const plots::figure fig = plots::figure::xy().line("Test", x, x);
    constexpr auto open = &plots::figure::interface<const plots::figure &>;
    EXPECT_TRUE(open(fig).settings().panel());
    constexpr auto show = &plots::matrix::show<const plots::matrix &>;
    static_assert(std::invocable<decltype(show), const plots::matrix &>);
}

/// Borders belong to the viewport, and undefined pixels never do.
TEST(Geometry, ViewportContainsItsBorder)
{
    const plots::detail::viewport rect{{10, 20}, {30, 40}};
    const auto [right, bottom] = rect.end();
    EXPECT_EQ(right, 40);
    EXPECT_EQ(bottom, 60);
    EXPECT_TRUE(rect.contains({10, 20}));
    EXPECT_TRUE(rect.contains({40, 60}));
    EXPECT_FALSE(rect.contains({41, 30}));
    EXPECT_FALSE(rect.contains({20, 19}));
    EXPECT_FALSE(rect.contains({std::numeric_limits<float>::quiet_NaN(), 30}));
}

/// Check the view helpers at their boundaries.
TEST(Geometry, AnglesSamplesAndChannels)
{
    using namespace plots::detail;
    EXPECT_EQ(latest_sample(0, 5), 4u);
    EXPECT_EQ(latest_sample(3, 5), 2u);
    EXPECT_EQ(wrap_turn(359), 359);
    EXPECT_EQ(wrap_turn(-370), -10);
    EXPECT_FLOAT_EQ(radians(450), std::numbers::pi_v<float> / 2);
    /* Screen Y grows downward, so a counterclockwise quarter turn points up. */
    const auto [x, y] = rotate({2, 1}, {1, 1}, 0, 1);
    EXPECT_FLOAT_EQ(x, 1);
    EXPECT_FLOAT_EQ(y, 0);
    for (int byte = 0; byte <= max_channel; ++byte)
    {
        EXPECT_EQ(channel_byte(channel_fraction(byte)), byte);
    }
    EXPECT_EQ(sample_alpha(.5f, {}, 7), .5f);
    EXPECT_EQ(sample_alpha(.5f, std::array{1.f, .5f}, 1), .25f);
}

/** One arrow points right in the first time step and up in the second one. Its tail must not move. */
TEST(Render, ArrowsFollowTheTimeStep)
{
    using namespace plots;
    const double t[]{0, 1}, zero[]{0, 0}, origin[]{0}, right[]{1, 0}, up[]{0, 1};
    const auto ink = rgb(173, 31, 57);
    const auto flat = figure::xy().quiver("Flat", t, origin, origin, right, up, {.longest = 1}).color(ink);
    const auto spatial = figure::xyz()
                             .quiver("Space", t, origin, origin, origin, right, zero, up, {.longest = 1})
                             .color(ink);
    /** Screen area covered by the arrow. */
    struct box
    {
        float left{FLT_MAX}, right{-FLT_MAX}, top{FLT_MAX}, bottom{-FLT_MAX};
    };
    const auto draw = [&](const figure &fig, double fraction) {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = {600, 600};
        io.Fonts->AddFontDefaultVector();
        unsigned char *pixels;
        int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        playback view(matrix(1, 1, {fig}), {.legend = false});
        view.seek(fraction);
        box area;
        for (int frame = 0; frame < 3; ++frame)
        {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("Arrow", nullptr, ImGuiWindowFlags_NoDecoration);
            view.draw();
            ImGui::End();
            ImGui::Render();
        }
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                if (vertex.col == IM_COL32(173, 31, 57, 255))
                {
                    const auto &[px, py] = vertex.pos;
                    area = {std::min(area.left, px), std::max(area.right, px), std::min(area.top, py),
                            std::max(area.bottom, py)};
                }
            }
        }
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
        return area;
    };
    const auto first = draw(flat, 0), last = draw(flat, 1);
    EXPECT_GT(first.right - first.left, 2 * (first.bottom - first.top)) << "Points right";
    EXPECT_GT(last.bottom - last.top, 2 * (last.right - last.left)) << "Points up";
    EXPECT_NEAR(first.left, (last.left + last.right) / 2, 2) << "The tail stays in place";
    EXPECT_NEAR(last.bottom, (first.top + first.bottom) / 2, 2);

    const auto rising = draw(spatial, 1), lying = draw(spatial, 0);
    EXPECT_GT(rising.bottom - rising.top, 2 * (rising.right - rising.left));
    EXPECT_GT(lying.right - lying.left, lying.bottom - lying.top);
}

/** ImPlot3D would silently skip the arrows that do not fit. */
TEST(Render, RefusesTooManyArrowsInSpace)
{
    using namespace plots;
    const auto field = [](std::size_t count) {
        std::vector<double> x(count), one(count, 1);
        x.back() = 1;
        return figure::xyz().quiver("Field", x, x, x, one, one, one);
    };
    EXPECT_NO_THROW(playback(matrix(1, 1, {field(4095)})));
    EXPECT_THROW(playback(matrix(1, 1, {field(4096)})), std::invalid_argument);
}

/** The tooltip must read the vector of the current time step, in both dimensions. */
TEST(Render, TooltipDescribesTheNearestArrow)
{
    using namespace plots;
    const double t[]{0, 1, 2}, x[]{0, 1}, u[]{1, 1, 1, 1, 1, 1};
    const auto count_vertices = [](const figure &fig, bool overlay) {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = {600, 600};
        io.Fonts->AddFontDefaultVector();
        unsigned char *pixels;
        int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        playback view(matrix(1, 1, {fig}), {.overlay = overlay});
        view.seek(1);
        for (int frame = 0; frame < 4; ++frame)
        {
            io.AddMousePosEvent(300, 300);
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("Arrows", nullptr, ImGuiWindowFlags_NoDecoration);
            view.draw();
            ImGui::End();
            ImGui::Render();
        }
        const int total = ImGui::GetDrawData()->TotalVtxCount;
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
        return total;
    };
    const auto flat = figure::xy().quiver("Flat", t, x, x, u, u);
    const auto spatial = figure::xyz().quiver("Space", t, x, x, x, u, u, u);
    constexpr int text = 100; /* Vertices of a few rows of text. */
    EXPECT_GT(count_vertices(flat, true), count_vertices(flat, false) + text);
    EXPECT_GT(count_vertices(spatial, true), count_vertices(spatial, false) + text);
}
