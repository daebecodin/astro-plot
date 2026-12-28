/** @file
 * Exercise headless ImGui rendering, camera interaction and embedded context isolation.
 */
#include "backend/implot/colors.h"
#include "backend/implot/drawing.h"
#include "backend/implot/playback.h"
#include "backend/places.h"
#include <algorithm>
#include <array>
#include <gtest/gtest.h>
#include <imgui.h>
#include <implot.h>
#include <implot3d.h>
#include <implot_internal.h>
#include <limits>
#include <numbers>
#include <ranges>
#include <span>
#include <utility>

namespace
{
using plots::implot::playback;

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

/** Draw sessions without a window and move a mouse over them. */
class screen
{
  public:
    static constexpr float size = 600;

    screen()
    {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset; /* Allow more than 65,535 vertices. */
        io.DeltaTime = .1f; /* The 3D menu waits for a possible second click. */
        io.DisplaySize = {size, size};
        io.Fonts->AddFontDefaultVector();
        unsigned char *pixels;
        int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }
    ~screen()
    {
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
    screen(const screen &) = delete;
    screen &operator=(const screen &) = delete;

    /// Draw a few frames, because the first ones still look for the size and the limits.
    const ImDrawData &draw(playback &view)
    {
        for (int frame = 0; frame < 4; ++frame)
        {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Screen", nullptr, ImGuiWindowFlags_NoDecoration);
            view.draw();
            ImGui::End();
            ImGui::Render();
        }
        return *ImGui::GetDrawData();
    }
    /// Press a mouse button at a position and let it go, as a person would.
    void click(playback &view, int button, float x, float y)
    {
        auto &io = ImGui::GetIO();
        io.AddMousePosEvent(x, y);
        draw(view);
        for (const bool down : {true, false})
        {
            io.AddMouseButtonEvent(button, down);
            draw(view);
        }
    }
};

/// Draw a figure without a window and count the vertices of one color.
int count_ink(const plots::figure &fig, plots::rgb color, const plots::window &settings = {})
{
    screen display;
    playback view(plots::matrix(1, 1, {fig}), settings);
    int count = 0;
    for (const auto *list : display.draw(view).CmdLists)
    {
        count += std::ranges::count(list->VtxBuffer, plots::detail::packed(color), &ImDrawVert::col);
    }
    return count;
}
} // namespace

TEST(Render, MixedGridResizesAndReopens)
{
    const double t[]{0, .1, 1}, x[]{1, 2, 3}, y[]{-1, 3, 1};
    const plots::series time("Time", t, "s");
    const plots::series first("First", x, "m"), second("Second", y, "m");
    const auto reference = plots::style{.width = 2,
                                        .opacity = .5f,
                                        .pattern = plots::pattern::dashed,
                                        .marker = plots::marker::down,
                                        .marker_size = 5,
                                        .marker_fill = plots::rgb(203, 85, 21),
                                        .marker_edge = plots::rgb(203, 85, 21)};
    auto a = plots::figure::xy()
                 .line(time, plots::group("Position", {first, second}))
                 .color(plots::rgb(19, 103, 211))
                 .style(reference)
                 .scatter("samples", t, x)
                 .color_by(time)
                 .colorbar()
                 .style({.opacity = .5f})
                 .animate({.time = time})
                 .ylim(-2, 4);
    auto c = plots::figure::xy()
                 .line("Positive", x, x, {.pattern = plots::pattern::dotted})
                 .color_by(time)
                 .colormap(plots::coolwarm)
                 .loglog()
                 .xlim(.1, 10);
    auto d = plots::figure::xyz()
                 .line("Height", t, y, x, {.pattern = plots::pattern::dashdotdot})
                 .color_by(time)
                 .colormap(plots::inferno)
                 .colorbar()
                 .scatter("Cloud", t, y, x)
                 .style({.marker = plots::marker::left, .marker_size = 5})
                 .color(plots::rgb(211, 103, 19))
                 .zlabel("Height")
                 .logz()
                 .fit();
    auto b = plots::figure::xyz()
                 .line("b", x, y, t, {.pattern = plots::pattern::dashdot})
                 .color_by(time)
                 .colormap(plots::magma)
                 .animate({.time = t})
                 .focus({.label = "b", .radius = 2})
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

        playback view(plots::matrix(2, 2, {a, b, c, d}));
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
                const auto magma = plots::detail::colormap_id(plots::magma);
                EXPECT_TRUE(contains(ImGui::ColorConvertFloat4ToU32(ImPlot::SampleColormap(.1f, magma))));
            }
        }
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
}

TEST(Render, StyleSpecificationsForBothDimensions)
{
    const auto appearance = plots::style{.color = plots::red,
                                         .width = 3,
                                         .opacity = .5f,
                                         .marker = plots::marker::asterisk,
                                         .marker_size = 6,
                                         .marker_fill = plots::blue,
                                         .marker_edge = plots::blue};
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
    const auto symbols = style{.marker = marker::star,
                               .marker_size = 6,
                               .marker_fill = rgb(173, 31, 57),
                               .marker_edge = rgb(35, 201, 71),
                               .marker_opacity = .5f,
                               .marker_every = 2,
                               .marker_offset = 1};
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
        const auto custom = style{.color = rgb(21, 38, 69),
                                  .width = 3,
                                  .marker_fill = white,
                                  .marker_edge = blue,
                                  .marker_width = 1.5f,
                                  .marker_opacity = .5f};
        const auto shaped = detail::specification<Spec>(custom, nullptr, true, 0);
        EXPECT_EQ(shaped.LineWeight, 1.5f);
        expect_color(shaped.MarkerLineColor, blue, .5f);
        expect_color(shaped.MarkerFillColor, white, .5f);
        auto outline = custom;
        outline.hollow = true;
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
        const auto fig = figure::xyz().scatter("Depth", x, y, z, {.marker = shape, .marker_size = 8});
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
    const auto ink = style{.color = rgb(173, 41, 77), .marker = marker::star, .marker_size = 5};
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
                         .animate({.time = t, .seconds = 5});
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
    const auto style = text_style{.color = rgb(17, 31, 51),
                                  .background = rgb(24, 63, 89),
                                  .border = rgb(46, 19, 78),
                                  .size = 14,
                                  .offset = {15, -20},
                                  .opacity = .5f,
                                  .arrow = true};
    const auto a = figure::xy()
                       .line("A", t, t)
                       .xlim(-1, 1)
                       .ylim(-1, 1)
                       .annotate(note<2>{.text = "Event", .x = 0, .y = 0, .from = 0, .style = style})
                       .animate({.time = t, .seconds = 4});
    const auto b = figure::xyz()
                       .line("B", t, t, t)
                       .xlim(-1, 1)
                       .ylim(-1, 1)
                       .zlim(-1, 1)
                       .annotate(note<3>{.text = "Event", .x = 0, .y = 0, .z = 0, .until = 0, .style = style})
                       .animate({.time = t, .seconds = 4});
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
    const auto ref = reference{
        .at = 10, .label = "Ten", .style = {.color = rgb(137, 73, 51), .pattern = pattern::dashed}, .in_legend = true};
    const auto a = figure::xy()
                       .scatter(scatter("A", x, y).points(points))
                       .symlogx()
                       .logy()
                       .xlim(-2, 2)
                       .ylim(.1, 200)
                       .xticks({.at = {-1, 0, 1}, .labels = {"L", "C", "R"}})
                       .hline(ref)
                       .vline({.at = 0})
                       .color_by(series("Scalar", y))
                       .colormap({.palette = turbo, .reverse = true})
                       .logcolor()
                       .colorbar({.format = scientific, .digits = 2})
                       .annotate({.text = "Rotated", .x = 1, .y = 100, .style = {.angle = 30}});
    const auto b = figure::xyz()
                       .scatter(scatter("B", x, y, x).points(points))
                       .xlim(-2, 2)
                       .ylim(0, 110)
                       .zlim(-2, 2)
                       .box_scale(1, .7, 1)
                       .symlogz()
                       .invertx()
                       .xyplane({.at = 0, .style = {.color = rgb(19, 61, 93), .opacity = .5f}})
                       .zformat({.format = scientific, .digits = 2})
                       .yticks({.at = {0, 50, 100}})
                       .xzplane({.at = 10})
                       .yzplane({.at = 0});
    const auto layout = matrix(1, 2, {a, b}).legend({.position = position::bottom, .horizontal = true});
    playback session(layout, {.zoom = false, .pan = false, .playback = true, .toolbar = true, .hover = true});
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
    const auto flat =
        figure::xy()
            .quiver({.label = "Flat", .time = t, .x = origin, .y = origin, .u = right, .v = up, .longest = 1})
            .color(ink)
            .legend(false);
    const auto spatial = figure::xyz()
                             .quiver({.label = "Space",
                                      .time = t,
                                      .x = origin,
                                      .y = origin,
                                      .z = origin,
                                      .u = right,
                                      .v = zero,
                                      .w = up,
                                      .longest = 1})
                             .color(ink)
                             .legend(false);
    /** Screen area covered by the arrow. */
    struct box
    {
        float left{FLT_MAX}, right{-FLT_MAX}, top{FLT_MAX}, bottom{-FLT_MAX};
    };
    const auto draw = [&](const figure &fig, double fraction) {
        screen display;
        playback view(matrix(1, 1, {fig}));
        view.seek(fraction);
        box area;
        for (const auto *list : display.draw(view).CmdLists)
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
        return figure::xyz().quiver({.label = "Field", .x = x, .y = x, .z = x, .u = one, .v = one, .w = one});
    };
    EXPECT_NO_THROW(playback(matrix(1, 1, {field(4095)})));
    EXPECT_THROW(playback(matrix(1, 1, {field(4096)})), std::invalid_argument);
}

/** The same goes for lines and markers. The largest accepted figure must be drawn completely. */
TEST(Render, RefusesTooManyPointsInSpace)
{
    using namespace plots;
    const auto ink = rgb(173, 31, 57);
    const auto points = [](std::size_t count) {
        std::vector<double> x(count);
        x.back() = 1;
        return x;
    };
    const auto accepts = [&](const auto &draw) {
        return [&](std::size_t count) {
            try
            {
                playback(matrix(1, 1, {draw(points(count))}));
                return true;
            }
            catch (const std::invalid_argument &)
            {
                return false;
            }
        };
    };
    const auto largest = [&](const auto &draw) {
        const auto counts = std::views::iota(std::size_t{2}, std::size_t{70'000});
        return *std::ranges::partition_point(counts, accepts(draw)) - 1;
    };
    constexpr int capacity = 65'535;
    for (const auto shape : {marker::circle, marker::square, marker::diamond, marker::up, marker::down, marker::left,
                             marker::right, marker::star, marker::pentagon, marker::hexagon, marker::asterisk,
                             marker::plus, marker::cross, marker::vertical, marker::horizontal})
    {
        /* A hollow marker needs all of its vertices. The outline of a filled one may be left out. */
        const auto look = style{.color = ink, .marker = shape, .hollow = true};
        const auto draw = [&](const auto &x) { return figure::xyz().scatter("A", x, x, x, look).legend(false); };
        const int limit = largest(draw), drawn = count_ink(draw(points(limit)), ink);
        EXPECT_EQ(drawn % limit, 0) << int(shape);
        EXPECT_GT(drawn + drawn / limit, capacity) << "One more would not fit " << int(shape);
    }
    const auto dots = [&](const auto &x) { return figure::xyz().scatter("A", x, x, x).color(ink).legend(false); };
    EXPECT_EQ(largest(dots), 6553u);
    EXPECT_GE(count_ink(dots(points(6553)), ink), 65'530);
    const auto line = [&](const auto &x) { return figure::xyz().line("A", x, x, x).color(ink).legend(false); };
    EXPECT_EQ(largest(line), 16'384u);
    EXPECT_EQ(count_ink(line(points(16'384)), ink), 4 * 16'383);

    const auto x = points(20'000);
    EXPECT_NO_THROW(playback(matrix(1, 1, {figure::xy().scatter("Flat", x, x)}))) << "Flat plots have no limit";
    EXPECT_NO_THROW(playback(matrix(1, 1, {figure::xyz().scatter("Few", x, x, x, {.marker_every = 10})})));
    EXPECT_THROW(playback(matrix(1, 1, {figure(line(points(16'384))), figure(line(x))})), std::invalid_argument);
}

/** The tooltip must read the vector of the current time step, in both dimensions. */
TEST(Render, TooltipDescribesTheNearestArrow)
{
    using namespace plots;
    const double t[]{0, 1, 2}, x[]{0, 1}, u[]{1, 1, 1, 1, 1, 1};
    const auto count_vertices = [](const figure &fig, bool hover) {
        screen display;
        ImGui::GetIO().AddMousePosEvent(screen::size / 2, screen::size / 2);
        playback view(matrix(1, 1, {fig}), {.hover = hover});
        view.seek(1);
        return display.draw(view).TotalVtxCount;
    };
    const auto flat = figure::xy().quiver({.label = "Flat", .time = t, .x = x, .y = x, .u = u, .v = u});
    const auto spatial =
        figure::xyz().quiver({.label = "Space", .time = t, .x = x, .y = x, .z = x, .u = u, .v = u, .w = u});
    constexpr int text = 100; /* Vertices of a few rows of text. */
    EXPECT_GT(count_vertices(flat, true), count_vertices(flat, false) + text);
    EXPECT_GT(count_vertices(spatial, true), count_vertices(spatial, false) + text);
}

/** Without a stroke, an animated line shows only its newest sample. The tooltip must not find the others. */
TEST(Render, TooltipSkipsSamplesThatAreNotDrawn)
{
    using namespace plots;
    const double x[]{0, 1, 2};
    playback view(matrix(1, 1, {figure::xy().line("Path", x, x, {.pattern = pattern::none}).animate({.time = x})}),
                  {.hover = true});
    view.seek(1);
    screen display;
    constexpr float corner = screen::size / 5;
    ImGui::GetIO().AddMousePosEvent(corner, screen::size - corner); /* Close to the first sample. */
    float end = 0; /* Where the line from the mouse to the sample ends. */
    for (const auto *list : display.draw(view).CmdLists)
    {
        for (const auto &vertex : list->VtxBuffer)
        {
            end = vertex.col == detail::packed(theme::dark.accent) ? std::max(end, vertex.pos.x) : end;
        }
    }
    EXPECT_GT(end, screen::size / 2) << "The newest sample is on the right";
}

/** A plain window shows nothing but the plot, wherever the mouse is. */
TEST(Render, WindowShowsValuesAndMenusOnlyOnRequest)
{
    using namespace plots;
    const double x[]{-1, 0, 1};
    const auto flat = figure::xy().line("Flat", x, x).legend(false);
    const auto spatial = figure::xyz().line("Space", x, x, x).legend(false);
    constexpr float outside = -1, center = screen::size / 2;
    const auto vertices = [](const figure &fig, const window &settings, float place, int button) {
        screen display;
        playback view(matrix(1, 1, {fig}), settings);
        display.click(view, button, place, place);
        return display.draw(view).TotalVtxCount;
    };
    constexpr int text = 40; /* Fewer vertices than any line of text needs. */
    for (const figure &fig : {figure(flat), figure(spatial)})
    {
        const int plain = vertices(fig, {}, outside, 1);
        EXPECT_NEAR(vertices(fig, {}, center, 1), plain, text) << "No coordinates, values or menu";
        EXPECT_GT(vertices(fig, {.hover = true}, center, 1), plain + text);
        const int buttons = vertices(fig, {.toolbar = true}, outside, 1);
        EXPECT_GT(buttons, plain + text) << "Settings and Reset";
        EXPECT_GT(vertices(fig, {.toolbar = true}, center, 1), buttons + text) << "The right-click menu";
    }
    const auto moving = figure::xy().line("Moving", x, x).animate({.time = x});
    EXPECT_GT(vertices(moving, {.playback = true}, outside, 1), vertices(moving, {}, outside, 1) + text);
}

/** An inset plays with its figure, takes the mouse and keeps the legend out of its corner. */
TEST(Render, DrawsInsetsInTheirCorner)
{
    using namespace plots;
    const double x[]{0, 1, 2, 3};
    const auto ink = rgb(173, 31, 57);
    /* Find the pixels of the inset's line, which only the inset has in this color. */
    const auto ink_area = [&](const figure &fig, double fraction, const window &settings = {}) {
        screen display;
        playback view(matrix(1, 1, {fig}), settings);
        view.seek(fraction);
        ImRect area{FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
        for (const auto *list : display.draw(view).CmdLists)
        {
            for (const auto &vertex : list->VtxBuffer)
            {
                if (vertex.col == detail::packed(ink))
                {
                    area.Add(vertex.pos);
                }
            }
        }
        return area;
    };
    constexpr float middle = screen::size / 2;
    const figure flat =
        figure::xy().line("Part", x, x).color(ink).xlim(0, 3).legend(false).animate({.time = x, .seconds = 4});
    const figure spatial =
        figure::xyz().line("Part", x, x, x).color(ink).xlim(0, 3).legend(false).animate({.time = x, .seconds = 4});
    for (const auto &small : {flat, spatial})
    {
        for (const auto &fig : {figure(figure::xy().line("All", x, x).inset(small)),
                                figure(figure::xyz().line("All", x, x, x).inset(small))})
        {
            const auto end = ink_area(fig, 1), start = ink_area(fig, .4);
            EXPECT_GT(end.Min.x, middle);
            EXPECT_LT(end.Max.y, middle) << "The top right corner";
            EXPECT_GT(end.GetWidth(), 20) << "Large enough to see";
            EXPECT_GT(end.GetWidth(), start.GetWidth() + 5) << "Follows the clock, although the figure itself is still";
        }
    }
    const auto low = ink_area(figure::xy().line("All", x, x).inset(flat, {.position = position::bottom_left}), 1);
    EXPECT_LT(low.Max.x, middle);
    EXPECT_GT(low.Min.y, middle);

    const auto fig = figure::xy().line("All", x, x).inset(flat);
    EXPECT_EQ(detail::legend_corner(fig), position::top_left);
    EXPECT_EQ(detail::legend_corner(figure::xy().line("All", x, x)), position::top_right);

    /* A drag that begins on the inset must not move the figure below it. */
    screen display;
    playback view(matrix(1, 1, {fig}));
    display.draw(view);
    const auto range = [&] {
        ImGui::NewFrame();
        ImGui::Begin("Screen", nullptr, ImGuiWindowFlags_NoDecoration);
        view.draw();
        ImGui::End();
        ImGui::Render();
        return ImPlot::GetCurrentContext()->Plots.GetByIndex(0)->XAxis(0).Range.Min;
    };
    const auto before = range();
    auto &io = ImGui::GetIO();
    const auto drag = [&](float px, float py) {
        io.AddMousePosEvent(px, py);
        display.draw(view);
        io.AddMouseButtonEvent(0, true);
        display.draw(view);
        io.AddMousePosEvent(px - 60, py);
        display.draw(view);
        io.AddMouseButtonEvent(0, false);
        display.draw(view);
        return range();
    };
    EXPECT_EQ(drag(470, 100), before);
    EXPECT_NE(drag(200, 450), before) << "Outside the inset it moves";
}

/** canvas() leaves the data and nothing around it, and clip(false) lets markers cross the edge. */
TEST(Render, FigureHidesItsOwnParts)
{
    using namespace plots;
    const double x[]{0, 1};
    const auto ink = rgb(173, 31, 57);
    const auto stars = [&] { return figure::xy().title("Title").scatter("A", x, x, {.marker = marker::star}); };
    EXPECT_GT(count_ink(stars(), theme::dark.axis), 0) << "Numbers and labels";
    EXPECT_GT(count_ink(stars(), theme::dark.title), 0);
    const auto bare = stars().canvas();
    EXPECT_EQ(count_ink(bare, theme::dark.axis) + count_ink(bare, theme::dark.title) +
              count_ink(bare, theme::dark.grid), 0);
    EXPECT_GT(count_ink(stars().canvas().color(ink), ink), 0) << "The data stay";
    EXPECT_GT(count_ink(stars().ticks(false), theme::dark.axis), 0) << "The labels stay";
    EXPECT_LT(count_ink(stars().ticks(false), theme::dark.axis), count_ink(stars(), theme::dark.axis));

    const auto clip_width = [&](const figure &fig) {
        screen display;
        playback view(matrix(1, 1, {fig}));
        float width = 0;
        for (const auto *list : display.draw(view).CmdLists)
        {
            for (const auto &command : list->CmdBuffer)
            {
                const auto indices = std::span(list->IdxBuffer.Data, list->IdxBuffer.Size)
                                         .subspan(command.IdxOffset, command.ElemCount);
                const bool draws_star = std::ranges::any_of(indices, [&](auto index) {
                    return list->VtxBuffer[command.VtxOffset + index].col == detail::packed(ink);
                });
                if (draws_star)
                {
                    width = std::max(width, command.ClipRect.z - command.ClipRect.x);
                }
            }
        }
        return width;
    };
    const auto free = stars().color(ink).legend(false);
    EXPECT_LT(clip_width(free), clip_width(figure::builder<2>(free).clip(false)));
}
