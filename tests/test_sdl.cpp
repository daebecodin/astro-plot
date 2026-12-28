/** @file
 * Check SDL rendering and offscreen PNG encoding and transparency.
 */
#include "backend/sdl_renderer.h"
#include "plots/implot.h"

#include <SDL3/SDL.h>
#include <concepts>
#include <gtest/gtest.h>
#include <imgui.h>
#include <implot.h>
#include <implot3d.h>
#include <utility>

namespace
{
class SDLWindow : public testing::Test
{
    /// Create isolated GUI and plotting contexts for the test.
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().Fonts->AddFontDefaultVector();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
    }

    /// Release resources owned by this test fixture.
    void TearDown() override
    {
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
};

TEST_F(SDLWindow, DrawResizeCloseAndReopen)
{
    const double t[]{0, .5, 1}, x[]{0, 1, 2}, y[]{1, 0, 1};
    const plots::series time("Time", t, "s");
    const plots::series a("A", x, "m"), b("B", y, "m");
    const auto stroke = plots::style()
                            .width(2)
                            .opacity(.75f)
                            .pattern(plots::pattern::long_dash)
                            .marker(plots::marker::hexagon, 5)
                            .marker_every(2)
                            .marker_width(1.5f)
                            .marker_color(plots::rgb(35, 150, 230))
                            .hollow();
    const auto lines = plots::group("Position", {plots::line(time, a, stroke), plots::line(time, b, stroke)});
    auto curve = plots::figure::xy()
                     .line(lines)
                     .fit()
                     .scatter("Samples", t, x)
                     .color_by(time)
                     .colormap(plots::plasma)
                     .colorbar();
    const auto orbit = plots::line("Path", x, y, t, stroke).color_by(time);
    auto path = plots::figure::xyz().line(orbit).equal().colormap(plots::grayscale).colorbar();
    plots::playback view(plots::matrix(1, 2, {curve, path}));
    for (int pass = 0; pass < 2; ++pass)
    {
        plots::detail::sdl_renderer renderer;
        int count{};
        auto windows = SDL_GetWindows(&count);
        ASSERT_EQ(count, 1);
        auto *window = windows[0];
        SDL_free(windows);
        for (int width : {840, 720})
        {
            ASSERT_TRUE(SDL_SetWindowSize(window, width, 480)) << SDL_GetError();
            ASSERT_TRUE(renderer.begin_frame());
            ImGui::NewFrame();
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Plots");
            view.draw();
            ImGui::End();
            ImGui::Render();
            ASSERT_GT(ImGui::GetDrawData()->TotalVtxCount, 100);
            renderer.present(ImGui::GetDrawData());
        }
        SDL_Event close{};
        close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        close.window.windowID = SDL_GetWindowID(window);
        ASSERT_TRUE(SDL_PushEvent(&close));
        EXPECT_FALSE(renderer.begin_frame());
    }
}
} // namespace

/** The base class can be named, and an address needs the kind of object show() is called on. */
static_assert(std::derived_from<plots::figure, plots::detail::displayable<plots::figure>>);
static_assert(std::invocable<decltype(&plots::matrix::show<const plots::matrix &>), const plots::matrix &,
                             const plots::window &>);

/**
 * Run the real window loop. A queued quit event closes each window on its first frame.
 *
 * Named and const plots keep their contents after being shown. Temporaries hand them over.
 */
TEST(Display, ShowKeepsNamedPlotsAndMovesTemporaries)
{
    ASSERT_TRUE(SDL_InitSubSystem(SDL_INIT_VIDEO)) << SDL_GetError();
    const auto open = [](auto &&plot) {
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        ASSERT_TRUE(SDL_PushEvent(&quit));
        std::forward<decltype(plot)>(plot).show();
        /* show() returned because its window handled the event. */
        EXPECT_FALSE(SDL_HasEvent(SDL_EVENT_QUIT));
    };
    constexpr double x[]{0, 1};
    auto builder = plots::figure::xy().line("Test", x, x);
    plots::figure fig = builder;
    plots::matrix grid({fig, fig});
    open(builder);
    open(std::as_const(builder));
    open(std::move(std::as_const(builder))); /* A const object cannot be moved from. */
    open(fig);
    open(std::as_const(fig));
    open(grid);
    open(std::as_const(grid));
    EXPECT_EQ(builder.lines().size(), 1u);
    EXPECT_EQ(fig.lines().size(), 1u);
    EXPECT_EQ(grid.size(), 2u);

    open(std::move(builder)); /* Hands over the figure part, just as moving the figure does. */
    open(std::move(fig));
    open(std::move(grid));
    EXPECT_TRUE(builder.lines().empty());
    EXPECT_TRUE(fig.lines().empty());
    EXPECT_EQ(grid.size(), 0u);

    open(plots::figure::xy().line("Test", x, x));
    open(plots::figure::xyz().line("Path", x, x, x));
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

TEST(Export, OffscreenPNG)
{
    const double x[]{0., 1., 2.}, y[]{-1., 1., 0.};
    auto fig = plots::figure::xy().line("Data", x, y);
    const auto dir = std::filesystem::temp_directory_path() / ("plot-" + std::to_string(SDL_GetTicksNS()));
    EXPECT_THROW(plots::implot::save(fig, "../bad.png", dir), std::invalid_argument);
    plots::implot::save(fig, "test", dir, {.width = 480, .height = 320, .transparent = true});
    const auto path = dir / "test.png";
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_LoadPNG(path.string().c_str()),
                                                                      SDL_DestroySurface);
    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->w, 480);
    EXPECT_EQ(image->h, 320);
    Uint8 r, g, b, a;
    ASSERT_TRUE(SDL_ReadSurfacePixel(image.get(), 0, 0, &r, &g, &b, &a));
    EXPECT_EQ(a, 0);
    bool drawn = false;
    for (int i = 20; i < 450; ++i)
    {
        if (SDL_ReadSurfacePixel(image.get(), i, 160, &r, &g, &b, &a) && a > 0)
        {
            drawn = true;
        }
    }
    EXPECT_TRUE(drawn);
    std::filesystem::remove(path);
    std::filesystem::remove(dir);
}

/** A failed export names the step that failed and adds the reason from SDL. */
TEST(Export, FailureNamesTheOperation)
{
    const double x[]{0., 1.};
    const auto fig = plots::figure::xy().line("Data", x, x);
    const auto dir = std::filesystem::temp_directory_path() / ("plot-" + std::to_string(SDL_GetTicksNS()));
    const auto blocked = dir / "test.png";
    std::filesystem::create_directories(blocked); /* A folder with this name cannot be overwritten. */

    std::string message;
    try
    {
        plots::save(fig, "test", dir, {.width = 64, .height = 64});
    }
    catch (const std::runtime_error &error)
    {
        message = error.what();
    }
    const std::string operation = "Saving the PNG failed: ";
    EXPECT_TRUE(message.starts_with(operation)) << message;
    EXPECT_GT(message.size(), operation.size());

    std::filesystem::remove(blocked);
    std::filesystem::remove(dir);
}
