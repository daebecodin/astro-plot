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

    EXPECT_TRUE(error_of([&] { plots::show(noted, backend::plotly); }).contains("Not supported by plotly"));
    EXPECT_TRUE(error_of([&] { plots::show(large, backend::implot); }).contains("ImPlot cannot draw"));
    EXPECT_TRUE(error_of([&] { plots::show(noted, backend(7)); }).contains("Unknown backend"));

    /* The window closes on its first frame. */
    ASSERT_TRUE(SDL_InitSubSystem(SDL_INIT_VIDEO)) << SDL_GetError();
    SDL_Event quit{.type = SDL_EVENT_QUIT};
    SDL_PushEvent(&quit);
    EXPECT_EQ(error_of([&] { plots::show(plots::matrix({noted, noted}), backend::implot, {.toolbar = true}); }), "");
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
} // namespace
