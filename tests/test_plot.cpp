/** @file
 * Exercise figure builders, matrix placement and linked navigation.
 */
#include "figure.h"
#include <cstddef>
#include <gtest/gtest.h>
#include <stdexcept>
#include <utility>

namespace
{
using plots::figure;
using plots::matrix;
constexpr double t[]{-2, -1, 2};
constexpr double x[]{1, 2, 3};
constexpr double y[]{2, 4, 8};

template <typename Builder, typename... Args>
concept accepts_line = requires(Builder fig, Args... args) {
    { fig.title("Test").line(args...) } -> std::same_as<Builder &>;
};

using flat = decltype(figure::xy());
using spatial = decltype(figure::xyz());
using plots::samples;
static_assert(accepts_line<flat, const char *, samples, samples>);
static_assert(!accepts_line<flat, const char *, samples, samples, samples>);
static_assert(accepts_line<spatial, const char *, samples, samples, samples>);
static_assert(!accepts_line<spatial, const char *, samples, samples>);
static_assert(accepts_line<flat, plots::series, plots::series>);
static_assert(!accepts_line<flat, plots::series, plots::series, plots::series>);
static_assert(accepts_line<spatial, plots::series, plots::series, plots::series>);
static_assert(!accepts_line<spatial, plots::series, plots::series>);

TEST(Matrix, InheritedAndExplicitClocks)
{
    auto a = figure::xy().line("A", x, y);
    EXPECT_THROW(a.animate(), std::invalid_argument);
    a.timeline({.time = plots::series("Time", t, "s")});
    auto b = figure::xyz().line("B", x, y, x).timeline({.time = plots::series("Time", t, "yr")});
    matrix panes({a, b});
    EXPECT_THROW(panes.animate(), std::invalid_argument);
    EXPECT_TRUE(panes.at(0, 0).times().empty());
    panes.animate({.time = t, .seconds = 4});
    EXPECT_EQ(panes.at(0, 0).duration(), 4);
    EXPECT_EQ(panes.at(0, 0).times().data(), panes.at(0, 1).times().data());
    const double one[]{0};
    auto snapshot = figure::xy().line("A", one, one).timeline({.time = plots::series("Time", one)});
    EXPECT_TRUE(snapshot.animate().times().empty());
}

/// Independent solvers agree on an epoch only up to roundoff, but a real offset must stay visible.
TEST(Matrix, SharesClocksWithinRoundoffOnly)
{
    const auto animate = [](plots::samples first, plots::samples second) {
        const auto pane = [](const char *label, plots::samples clock) {
            return figure::xy().line(label, clock, clock).timeline({.time = plots::series("Time", clock, "s")});
        };
        matrix panes({pane("A", first), pane("B", second)});
        panes.animate();
        return panes.at(0, 1).times().front();
    };
    constexpr double clock[]{0, .1, .2}, rounded[]{0, .1 * (1 + 1e-8), .2 * (1 - 1e-8)};
    EXPECT_NO_THROW((void)animate(clock, rounded));
    EXPECT_NO_THROW((void)animate(rounded, clock));

    constexpr double shifted[]{0, .1, .21};
    EXPECT_THROW((void)animate(clock, shifted), std::invalid_argument);
    EXPECT_THROW((void)animate(clock, plots::samples(clock).first(2)), std::invalid_argument);

    /* A quarter-interval offset is tiny relative to a late epoch. */
    constexpr double late[]{1e6, 1e6 + 1, 1e6 + 2}, offset[]{1e6 + .25, 1e6 + 1.25, 1e6 + 2.25};
    EXPECT_THROW((void)animate(late, offset), std::invalid_argument);
}

TEST(Figure, OwnsSamplesAndSharesImmutableLines)
{
    double data[]{3, 2, 1};
    auto a = figure::xy().line("a", t, data);
    data[0] = 4;
    auto b = a;
    b.line("b", t, y);
    ASSERT_EQ(a.lines().size(), 1u);
    EXPECT_EQ(b.lines().size(), 2u);
    EXPECT_EQ(a.lines()[0], b.lines()[0]);
    EXPECT_EQ(a.lines().front()->y.front(), 3);
}

TEST(Figure, RejectsInvalidSeries)
{
    const double one[]{0};
    EXPECT_THROW(figure::xyz().line("a", x, y, one), std::invalid_argument);
    EXPECT_THROW(figure::xy().line("a", x, one), std::invalid_argument);
    EXPECT_THROW(figure::xy().line("a", {}, {}), std::invalid_argument);
    EXPECT_THROW(figure::xy().line("a", x, y).line("a", x, y), std::invalid_argument);
}

TEST(Figure, IrregularPlaybackAndFocus)
{
    auto fig = figure::xyz()
                   .line("a", t, x, y)
                   .line("b", x, t, y)
                   .animate({.time = t, .seconds = 5})
                   .focus({.label = "b", .radius = 1});
    ASSERT_TRUE(fig.focus());
    const auto &[index, radius] = *fig.focus();
    EXPECT_EQ(index, 1u);
    EXPECT_EQ(radius, 1);
    EXPECT_EQ(fig.visible(0), 1u);
    EXPECT_EQ(fig.visible(.24), 1u);
    EXPECT_EQ(fig.visible(.25), 2u);
    EXPECT_EQ(fig.visible(.99), 2u);
    EXPECT_EQ(fig.visible(1), 3u);
    EXPECT_EQ(fig.visible(2), 3u);
}

TEST(Figure, ValidatesPlaybackAndFocus)
{
    const double repeated[]{1, 1, 2}, two[]{1, 2};
    auto fig = figure::xy().line("a", x, y);
    EXPECT_THROW(fig.focus({.label = "b", .radius = 1}), std::invalid_argument);
    EXPECT_THROW(fig.focus({.label = "a", .radius = 0}), std::invalid_argument);
    EXPECT_THROW(fig.animate({.time = repeated}), std::invalid_argument);
    EXPECT_THROW(fig.animate({.time = two}), std::invalid_argument);
    EXPECT_THROW(fig.animate({.time = t, .seconds = 0}), std::invalid_argument);
    fig.animate({.time = t});
    EXPECT_THROW(fig.line("b", two, two), std::invalid_argument);
}

TEST(Matrix, RowMajorMixedGrid)
{
    auto a = figure::xy().line("a", x, y);
    auto b = figure::xyz().line("b", x, y, t);
    auto grid = matrix(1, 2, {a, b});
    EXPECT_EQ(grid.rows(), 1u);
    EXPECT_EQ(grid.columns(), 2u);
    EXPECT_FALSE(grid.figures()[0].spatial());
    EXPECT_TRUE(grid.figures()[1].spatial());
    EXPECT_THROW(matrix(1, 1, {a, b}), std::invalid_argument);
    EXPECT_THROW(matrix(0, 0, {}), std::invalid_argument);
    EXPECT_THROW(matrix(1, 1, {figure::xy()}), std::invalid_argument);
}

TEST(Matrix, AutomaticAndExplicitRows)
{
    const auto a = figure::xy().line("A", t, x);
    const auto b = figure::xy().line("B", t, y);
    const auto c = figure::xyz().line("C", x, y, t);
    auto automatic = matrix({c, a, b});
    EXPECT_EQ(automatic.size(), 3u);
    EXPECT_EQ(&automatic.at(0, 0), &automatic.at(1, 0));
    EXPECT_TRUE(automatic.at(1, 0).spatial());
    automatic.add(a).add(b);
    EXPECT_EQ(automatic.rows(), 2u);
    EXPECT_EQ(automatic.columns(), 3u);
    EXPECT_THROW((void)automatic.at(1, 2), std::out_of_range);
    auto rows = matrix({{c}, {a, b}, {a, b, c}}).spacing(4);
    EXPECT_EQ(rows.rows(), 3u);
    EXPECT_EQ(rows.columns(), 3u);
    EXPECT_EQ(rows.size(), 6u);
    EXPECT_TRUE(rows.at(2, 2).spatial());
    EXPECT_THROW((void)rows.at(0, 1), std::out_of_range);
    EXPECT_THROW(matrix({{a}, {}}), std::invalid_argument);
    EXPECT_THROW(rows.spacing(-1), std::invalid_argument);
}

template <class T>
concept subscriptable = requires(T layout) { std::forward<T>(layout)[0, 0]; };

/// Named matrices lend their figures. A temporary would leave the reference dangling.
static_assert(subscriptable<matrix &>);
static_assert(subscriptable<const matrix &>);
static_assert(!subscriptable<matrix>);
static_assert(!subscriptable<const matrix>);

TEST(Matrix, SubscriptFindsTheSameFiguresAsAt)
{
    const auto a = figure::xy().line("A", t, x);
    const auto b = figure::xy().line("B", t, y);
    const matrix featured({a, b, a}), grid(2, 2, {a, b, a}), rows({{a}, {b, a}});
    for (const auto *layout : {&featured, &grid, &rows})
    {
        std::size_t missing = 0;
        for (std::size_t row = 0; row <= layout->rows(); ++row)
        {
            for (std::size_t column = 0; column <= layout->columns(); ++column)
            {
                const figure *expected = nullptr;
                try
                {
                    expected = &layout->at(row, column);
                }
                catch (const std::out_of_range &)
                {
                    ++missing;
                    EXPECT_THROW((void)((*layout)[row, column]), std::out_of_range) << row << ", " << column;
                    continue;
                }
                EXPECT_EQ(&((*layout)[row, column]), expected) << row << ", " << column;
            }
        }
        /* Five cells lie past the edges. The grid and the short row each have one empty cell. */
        EXPECT_EQ(missing, layout == &featured ? 5u : 6u);
    }
    /* The large left figure of a three-figure layout covers both rows. */
    EXPECT_EQ(&(featured[0, 0]), &(featured[1, 0]));
    EXPECT_EQ(&(featured[1, 1]), &featured.figures()[2]);
}

TEST(Matrix, IncrementalFillAndLinkValidation)
{
    auto a = figure::xy().line("A", x, y);
    auto b = figure::xy().line("B", x, y);
    auto fixed = matrix(2, 2);
    fixed.add(a).add(b).sharex().sharey().legend();
    EXPECT_EQ(fixed.size(), 2u);
    EXPECT_EQ(fixed.capacity(), 4u);
    EXPECT_THROW(fixed.add(a.logx()), std::invalid_argument);
    EXPECT_EQ(fixed.size(), 2u);
    fixed.add(b).add(b);
    EXPECT_THROW(fixed.add(b), std::length_error);
    auto stack = matrix({{b}, {b}}).sharex();
    EXPECT_EQ(stack.rows(), 2u);
    EXPECT_EQ(stack.columns(), 1u);
    auto c = figure::xy().line("C", x, y).xlim(1, 2);
    EXPECT_THROW(matrix({c, b.xlim(1, 3)}).sharex(), std::invalid_argument);
    EXPECT_NO_THROW(matrix({c, b.xlim(1, 2)}).sharex());
    static_assert(plots::limits{1, 2} == plots::limits{1, 2});
    static_assert(plots::limits{1, 2} != plots::limits{1, 3} && plots::limits{1, 2} != plots::limits{0, 2});
    auto time = figure::xy().line(plots::series("t", x, "s"), plots::series("y", y));
    auto length = figure::xy().line(plots::series("x", x, "m"), plots::series("y", y));
    EXPECT_THROW(matrix({time, length}).sharex(), std::invalid_argument);
}
} // namespace

TEST(Figure, InitialViewInDegrees)
{
    const auto [elevation, azimuth] = plots::figure::xyz().initial_view();
    EXPECT_EQ(elevation, 22.5);
    EXPECT_EQ(azimuth, -45);
    const plots::figure fig = plots::figure::xyz({.elevation = 30, .azimuth = 45});
    const auto [pitch, heading] = fig.initial_view();
    EXPECT_EQ(pitch, 30);
    EXPECT_EQ(heading, 45);
    EXPECT_THROW((void)plots::figure::xyz({.elevation = NAN}), std::invalid_argument);
    EXPECT_THROW((void)plots::figure::xyz({.azimuth = INFINITY}), std::invalid_argument);
}
