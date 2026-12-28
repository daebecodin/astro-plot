/** @file
 * Check that a program can choose the backend at run time, for windows and for files.
 */
#include "plots/backend.h"

#include <SDL3/SDL.h>
#include <concepts>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
/// Return the error of a call, or nothing if it worked.
std::string error_of(auto call)
{
    try
    {
        call();
    }
    catch (const std::invalid_argument &error)
    {
        return error.what();
    }
    return {};
}

const std::vector<double> many(20'000, 1);
const plots::figure noted = plots::figure::xy().line("A", many, many).annotate({.text = "Here", .x = 1, .y = 1});
const plots::figure large = plots::figure::xyz().line("B", many, many, many);

/** Both namespaces have the same functions, so an alias or a using-declaration can stand for either one. */
template <class Plot> constexpr bool same_functions()
{
    using show_function = void (*)(const Plot &, const plots::window &);
    using save_function = void (*)(const Plot &, const plots::output &);
    [[maybe_unused]] constexpr show_function shows[]{plots::plotly::show, plots::implot::show};
    [[maybe_unused]] constexpr save_function saves[]{plots::plotly::save, plots::implot::save};
    return true;
}
static_assert(same_functions<plots::figure>() && same_functions<plots::matrix>());
static_assert(!std::default_initializable<plots::output>, "A file needs a name");

TEST(Backend, NamespacesAreCalledTheSameWay)
{
    const plots::window controls{.toolbar = true};
    {
        namespace plt = plots::plotly;
        EXPECT_TRUE(error_of([] { plt::show(noted); }).contains("Not supported by plotly"));
        EXPECT_TRUE(error_of([&] { plt::save(noted, {.file = "a", .window = controls}); }).contains("Not supported"));
        using plt::show;
        EXPECT_TRUE(error_of([&] { show(noted, controls); }).contains("Not supported by plotly"));
    }
    {
        namespace plt = plots::implot;
        EXPECT_TRUE(error_of([] { plt::show(large); }).contains("ImPlot cannot draw"));
        EXPECT_TRUE(error_of([&] { plt::save(large, {.file = "a", .window = controls}); }).contains("ImPlot cannot"));
        using plt::show;
        EXPECT_TRUE(error_of([&] { show(large, controls); }).contains("ImPlot cannot draw"));
    }
}

/** Each figure is one that only the other backend can draw, so its error shows who was asked. */
TEST(Backend, OpensWithTheChosenOne)
{
    using plots::backend;
    const auto open = [](const auto &plot, const plots::display &options) {
        return error_of([&] { plot.show(options); });
    };
    EXPECT_TRUE(open(large, {.backend = backend::implot}).contains("ImPlot cannot draw"));
    EXPECT_TRUE(open(noted, {.window = {.toolbar = true}}).contains("Not supported by plotly")) << "The default";
    EXPECT_TRUE(open(plots::matrix({noted}), {}).contains("Not supported by plotly"));
    EXPECT_TRUE(open(noted, {.backend = backend(7)}).contains("Unknown backend"));

    /* The names in the braces choose between the window settings and the options with a backend. */
    EXPECT_TRUE(error_of([&] { noted.show({.playback = true}); }).contains("Not supported by plotly"));
    EXPECT_TRUE(error_of([&] { large.show({.backend = backend::implot}); }).contains("ImPlot cannot draw"));

    /* Each window closes on its first frame. */
    ASSERT_TRUE(SDL_InitSubSystem(SDL_INIT_VIDEO)) << SDL_GetError();
    for (const auto &layout : {plots::matrix({noted}), plots::matrix({noted, noted})})
    {
        SDL_Event quit{.type = SDL_EVENT_QUIT};
        SDL_PushEvent(&quit);
        EXPECT_EQ(error_of([&] { layout.show({.backend = backend::implot, .window = {.toolbar = true}}); }), "");
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

/** Without a backend, Plotly writes the file. Here it finds no browser for pictures, so its error shows it. */
TEST(Backend, SavesWithTheChosenOne)
{
    using plots::backend;
    const auto dir = std::filesystem::temp_directory_path() / std::format("backend-test-{}", SDL_GetTicksNS());
    setenv("PLOTS_BROWSER", (dir / "missing").c_str(), 1);
    const double x[]{0, 1};
    const auto fig = plots::figure::xy().line("A", x, x);
    const auto error = [&](const plots::save_options &options) { return error_of([&] { fig.save(options); }); };
    EXPECT_TRUE(error({.file = "a.html", .folder = dir, .fraction = .5}).contains("only for PNG files"));
    EXPECT_TRUE(
        error({.backend = backend::implot, .file = "a.html", .folder = dir, .width = 9}).contains("only for PNG"));
    EXPECT_TRUE(error({.backend = backend(7), .file = "a", .folder = dir}).contains("Unknown backend"));
    EXPECT_FALSE(std::filesystem::exists(dir)) << "An error leaves nothing behind";
    EXPECT_THROW(fig.save({.file = "a", .folder = dir}), std::runtime_error) << "A picture from Plotly";

    fig.save({.file = "orbit.html", .folder = dir, .window = {.toolbar = true}});
    plots::matrix({fig, fig}).save({.file = "two.html", .folder = dir});
    fig.save({.backend = backend::implot, .file = "orbit", .folder = dir, .width = 64, .height = 48});
    for (const auto *name : {"orbit.html", "two.html", "orbit.png"})
    {
        EXPECT_GT(std::filesystem::file_size(dir / name), 100u) << name;
    }

    /* A page always comes from Plotly, so both backends write the same one. */
    fig.save({.backend = backend::implot, .file = "same.html", .folder = dir, .window = {.toolbar = true}});
    const auto content = [&](const char *name) {
        std::ifstream page(dir / name);
        return std::string(std::istreambuf_iterator<char>(page), {});
    };
    EXPECT_EQ(content("same.html"), content("orbit.html"));

    const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(
        SDL_LoadPNG((dir / "orbit.png").string().c_str()), SDL_DestroySurface);
    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->w, 64);
    EXPECT_EQ(image->h, 48);
    unsetenv("PLOTS_BROWSER");
    std::filesystem::remove_all(dir);
}
} // namespace
