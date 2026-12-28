/** @file
 * Check that a program can choose the backend at run time.
 */
#include "plots/backend.h"

#include <SDL3/SDL.h>
#include <gtest/gtest.h>
#include <string>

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

/** Each figure is one that only the other backend can draw, so its error shows who was asked. */
TEST(Backend, OpensWithTheChosenOne)
{
    using plots::backend;
    const std::vector<double> x(20'000, 1);
    const plots::figure noted = plots::figure::xy().line("A", x, x).annotate(1, 1, "Here");
    const plots::figure large = plots::figure::xyz().line("B", x, x, x);
    const auto open = [](const auto &plot, const plots::display &options) {
        const auto member = error_of([&] { plot.show(options); });
        EXPECT_EQ(member, error_of([&] { plots::show(plot, options); })) << "Both spellings do the same";
        return member;
    };
    EXPECT_TRUE(open(noted, {.backend = backend::plotly}).contains("Not supported by plotly"));
    EXPECT_TRUE(open(plots::matrix({noted}), {.backend = backend::plotly}).contains("Not supported by plotly"));
    EXPECT_TRUE(open(large, {.window = {.toolbar = true}}).contains("ImPlot cannot draw")) << "The default";
    EXPECT_TRUE(open(noted, {.backend = backend(7)}).contains("Unknown backend"));

    /* The names in the braces choose between the window settings and the options with a backend. */
    EXPECT_TRUE(error_of([&] { large.show({.playback = true}); }).contains("ImPlot cannot draw"));
    EXPECT_TRUE(error_of([&] { noted.show({.backend = backend::plotly}); }).contains("Not supported by plotly"));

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
} // namespace
