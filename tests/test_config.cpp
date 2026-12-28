/** @file
 * Verify the settings of windows, figures, axes and points.
 */
#include "backend/stroke.h"
#include "figure.h"
#include <array>
#include <gtest/gtest.h>

namespace
{
using namespace plots;
template <class T>
concept has_plane = requires(T fig) { fig.xyplane({.at = 0}); };
template <class T>
concept has_line = requires(T fig) { fig.hline({.at = 0}); };
static_assert(has_plane<figure::builder<3>> && !has_plane<figure::builder<2>>);
static_assert(has_line<figure::builder<2>> && !has_line<figure::builder<3>>);
constexpr double x[]{1, 2, 3}, y[]{-1, 0, 1};

TEST(Config, WindowHoldsOnlyThePlotByDefault)
{
    constexpr auto moves = [](const window &settings) {
        return std::array{settings.can_zoom(), settings.can_pan(), settings.can_rotate()};
    };
    const window plain{};
    EXPECT_FALSE(plain.playback || plain.toolbar || plain.hover);
    EXPECT_EQ(moves(plain), (std::array{true, true, true})) << "Nothing visible, so it can stay on";
    const window locked{.hover = true, .input = false};
    EXPECT_EQ(moves(locked), (std::array{false, false, false}));
    EXPECT_FALSE(locked.can_hover());
}

/** One figure without data can prepare the look of many. */
TEST(Config, PreparedFigureIsCopied)
{
    const series time("Time", x, "s"), energy("Energy", y, "J");
    const auto prepared = figure::xy().canvas().title("Energy").legend();
    const figure first = figure::builder<2>(prepared).line(time, energy);
    const figure second = figure::builder<2>(prepared).scatter(time, energy).ticks();
    EXPECT_TRUE(prepared.lines().empty());
    for (const auto &fig : {first, second})
    {
        EXPECT_EQ(fig.lines().size(), 1u);
        EXPECT_EQ(fig.title(), "Energy") << "A call after canvas() brings this part back";
        EXPECT_TRUE(fig.xaxis().label.empty() && fig.yaxis().label.empty()) << "A named series must not undo canvas()";
        EXPECT_TRUE(fig.legend_visible() && !fig.grid_visible());
    }
    EXPECT_FALSE(first.ticks_visible());
    EXPECT_TRUE(second.ticks_visible());
    EXPECT_FALSE(figure::xy().colorbar().canvas().has_colorbar());
}

TEST(Config, InsetsNeedDataAndSpace)
{
    const figure small = figure::xy().line("Part", x, y);
    const auto fig = figure::xyz()
                         .line("Path", x, y, x)
                         .inset(small, {.share = .5})
                         .inset(small, {.position = position::bottom_left});
    ASSERT_EQ(fig.insets().size(), 2u);
    EXPECT_EQ(fig.insets()[0].options.position, position::top_right) << "Each option has its own default";
    EXPECT_EQ(fig.insets()[1].options.share, .35);
    EXPECT_EQ(fig.insets()[1].content->lines(), small.lines()) << "Shares the samples";

    EXPECT_THROW(figure::xy().inset(figure::xy()), std::invalid_argument);
    EXPECT_THROW(figure::xy().inset(fig), std::invalid_argument) << "An inset in an inset";
    for (const double share : {0., 1., std::numeric_limits<double>::quiet_NaN()})
    {
        EXPECT_THROW(figure::xy().inset(small, {.share = share}), std::invalid_argument) << share;
    }
}

TEST(Config, AxisSettingsAndReferences)
{
    const reference guide{.at = 0, .label = "Zero", .style = {.pattern = pattern::dashed}, .in_legend = true};
    const auto fig = figure::xy()
                         .line("Signal", x, y)
                         .symlogy()
                         .hline(guide)
                         .vline({.at = 1})
                         .yticks({.at = {-1, 0, 1}, .labels = {"Low", "Center", "High"}})
                         .yformat({.format = scientific, .digits = 3})
                         .ybounds(-4, 4)
                         .yzoom(.1, 8)
                         .inverty()
                         .fity(false);
    EXPECT_EQ(fig.lines().size(), 1u);
    ASSERT_EQ(fig.guides().size(), 2u);
    const auto &horizontal = fig.guides().front();
    EXPECT_EQ(horizontal.axis, 1u);
    EXPECT_TRUE(horizontal.in_legend);
    EXPECT_EQ(horizontal.appearance.pattern, pattern::dashed);
    auto copy = fig;
    const auto &[fit, invert, bounds, zoom, ticks, numbers] = copy.options(1);
    ASSERT_TRUE(ticks && numbers && bounds && zoom);
    EXPECT_STREQ(ticks->strings()[1], "Center");
    EXPECT_TRUE(invert);
    EXPECT_EQ(fit, false);
    const auto [mode, precision] = *numbers;
    EXPECT_EQ(mode, format::scientific);
    EXPECT_EQ(precision, 3);
    EXPECT_DOUBLE_EQ(detail::interpolate(-10, 10, .5, scale::symlog), 0);
    EXPECT_THROW(figure::xy().symlogx().equal(), std::invalid_argument);
    EXPECT_THROW(figure::xy().xticks({.at = {1, 2}, .labels = {"one"}}), std::invalid_argument);
    EXPECT_THROW(figure::xy().xticks({.at = {0, 1}}).logx(), std::invalid_argument);
    EXPECT_THROW(figure::xy().hline({.at = 0}).logy(), std::invalid_argument);
    EXPECT_THROW(figure::xy().logy().hline({.at = 0}), std::invalid_argument);
    EXPECT_THROW(figure::xy().hline({.label = "Nowhere"}), std::invalid_argument);
    EXPECT_THROW(figure::xy().hline({.at = 0, .in_legend = true}), std::invalid_argument);
    EXPECT_THROW(figure::xy().legend({.padding = -1}), std::invalid_argument);
    EXPECT_THROW(figure::xy().legend({.size = 0}), std::invalid_argument);
    EXPECT_THROW(figure::xy().xformat({.format = fixed, .digits = 18}), std::invalid_argument);
    EXPECT_THROW(figure::xyz().box_scale(1, 0, 1), std::invalid_argument);
    EXPECT_THROW(figure::xyz().xyplane({.at = NAN}), std::invalid_argument);
}

TEST(Config, PointArraysAndScalarSize)
{
    const auto item = scatter("Cloud", x, y).points({.colors = {red, green, blue}}).size_by(series("Mass", x));
    const auto fig = figure::xy().scatter(item);
    const auto &ink = fig.styles().front().appearance;
    ASSERT_NE(ink.points(), nullptr);
    EXPECT_EQ(ink.points()->sizes, (std::vector<float>{2, 5, 8}));
    EXPECT_EQ(ink.points()->colors.front(), red);
    const auto direct = figure::xy()
                            .scatter("A", x, y)
                            .points({.edges = {blue, white, black}})
                            .size_by(series("Signal", y), {.small = 1, .large = 7});
    const auto &appearance = direct.styles().front().appearance;
    ASSERT_NE(appearance.points(), nullptr);
    EXPECT_EQ(appearance.points()->sizes, (std::vector<float>{1, 4, 7}));
    EXPECT_EQ(appearance.points()->edges.back(), black);
    EXPECT_THROW(scatter("A", x, y).points({.sizes = {1, 2}}), std::invalid_argument);
    EXPECT_THROW(scatter("A", x, y).points({.sizes = {1, -2, 3}}), std::invalid_argument);
    EXPECT_THROW(scatter("A", x, y).points({.opacity = {1, 2, 3}}), std::invalid_argument);
    EXPECT_THROW(scatter("A", x, y).size_by(series("Mass", x), {.small = 10, .large = 3}), std::invalid_argument);
    EXPECT_THROW(figure::xy().scatter("A", x, y).color_by(series("Y", y)).logcolor(), std::invalid_argument);
    EXPECT_THROW(figure::xy().logcolor().clim(0, 1), std::invalid_argument);
}
} // namespace
