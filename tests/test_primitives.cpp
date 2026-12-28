/** @file
 * Exercise independent line and scatter datasets and their grouping rules.
 */
#include "figure.h"
#include <gtest/gtest.h>

namespace
{
using namespace plots;
constexpr double t[]{0, 1, 2}, x[]{1, 3, 5}, y[]{2, 4, 8}, short_x[]{1, 2};
constexpr auto stroke = style{.color = rgb(10, 50, 190), .width = 2, .marker = marker::down, .marker_size = 5};
const series time("Time", t, "s"), energy("Energy", y, "J", stroke);

template <class Fig, class Item>
concept accepts_line = requires(Fig f, Item item) { f.line(item); };
template <class Fig, class Item>
concept accepts_scatter = requires(Fig f, Item item) { f.scatter(item); };

using path = decltype(line("Orbit", t, x, y, stroke));
using cloud = decltype(scatter(time, energy, stroke));
static_assert(accepts_line<figure::builder<3>, path>);
static_assert(!accepts_line<figure::builder<2>, path>);
static_assert(!accepts_scatter<figure::builder<3>, path>);
static_assert(accepts_scatter<figure::builder<2>, cloud>);
static_assert(!accepts_line<figure::builder<2>, cloud>);
static_assert(!accepts_scatter<figure::builder<3>, cloud>);

TEST(Primitives, ConstructorStylesMergeWithoutMutatingSeries)
{
    const auto item = line(time, energy, style{.width = 3});
    auto fig = figure::xy().line(item).color(red);
    auto other = figure::xy().line(time, energy);
    const auto &appearance = fig.styles().front().appearance;
    EXPECT_EQ(appearance.color, red);
    EXPECT_EQ(appearance.width, 3);
    EXPECT_EQ(appearance.marker, marker::down);
    EXPECT_EQ(fig.title(), "Energy vs Time");
    EXPECT_EQ(fig.lines().front()->y.values().data(), energy.values().data());
    const auto &inherited = other.styles().front().appearance;
    EXPECT_EQ(inherited.width, 2);
    EXPECT_EQ(inherited.color, stroke.color);
    EXPECT_EQ(energy.appearance().width, 2);
    EXPECT_EQ(fig.lines().front(), item.data());
}

TEST(Primitives, IndependentScatterAndDirectCallsShareBehavior)
{
    double input[]{1, 3, 5};
    auto points = scatter("Cloud", input, y, t, stroke).color_by(time);
    input[0] = 8;
    auto fig = figure::xyz().line("Path", x, y, t, stroke).scatter(points);
    auto direct = figure::xyz().scatter("Cloud", x, y, t, stroke).color_by(time);
    EXPECT_EQ(fig.lines().back()->x.front(), 1);
    EXPECT_EQ(points.name(), "Cloud");
    const auto &[kind, appearance, mapped, arrows] = fig.styles().back();
    const auto &[other, overrides, field, vectors] = direct.styles().back();
    EXPECT_EQ(kind, detail::primitive::scatter);
    EXPECT_EQ(kind, other);
    EXPECT_EQ(appearance.width, overrides.width);
    ASSERT_TRUE(mapped && field);
    EXPECT_EQ(mapped->field.values().data(), time.values().data());
    fig.color(blue);
    EXPECT_FALSE(mapped);
    auto again = figure::xyz().scatter(points);
    EXPECT_TRUE(again.styles().front().mapped);
}

TEST(Primitives, StyledSeriesAndSharedAxis)
{
    const series a("A", x, stroke), b("B", y, style{.color = orange});
    auto fig = figure::xy().scatter(time, group("Position", {a, b}), {.opacity = .5f});
    const auto &first = fig.styles().front();
    const auto &second = fig.styles().back();
    EXPECT_EQ(first.kind, detail::primitive::scatter);
    EXPECT_EQ(first.appearance.color, stroke.color);
    EXPECT_EQ(second.appearance.color, orange);
    EXPECT_EQ(first.appearance.opacity, .5f);
    EXPECT_EQ(second.appearance.opacity, .5f);
    EXPECT_EQ(fig.title(), "Position vs Time");
}

TEST(Primitives, ValidateBeforeDrawing)
{
    EXPECT_THROW((void)line("bad", x, short_x, stroke), std::invalid_argument);
    EXPECT_THROW((void)scatter("bad", x, y, short_x), std::invalid_argument);
    EXPECT_THROW((void)line("", x, y), std::invalid_argument);
    EXPECT_THROW((void)scatter("bad##label", x, y), std::invalid_argument);
    plots::scatter points("Cloud", x, y, stroke);
    EXPECT_THROW(points.color_by(series("Short", short_x)), std::invalid_argument);
    auto fig = figure::xy().line("Reference", t, x).color_by(time);
    EXPECT_THROW(fig.scatter(points.color_by(energy)), std::invalid_argument);
    EXPECT_EQ(fig.lines().size(), 1u);
}

TEST(IndependentGroups, BenchmarkCurvesHaveIndependentSamplesAndStyles)
{
    const plots::line a("A", x, y, stroke);
    auto b = line("B", short_x, short_x, style{.color = gray, .marker = marker::diamond});
    const auto runs = group("Integrators", {a, b});
    auto fig = figure::xy().line(runs).loglog().xlabel("Error").ylabel("Runtime (s)");
    EXPECT_EQ(fig.lines().size(), 2u);
    EXPECT_EQ(fig.lines()[0], a.data());
    EXPECT_EQ(fig.lines()[1], b.data());
    const auto &first = fig.styles().front();
    const auto &second = fig.styles().back();
    EXPECT_EQ(first.appearance.marker, marker::down);
    EXPECT_EQ(second.appearance.marker, marker::diamond);
    EXPECT_EQ(second.appearance.color, gray);
    EXPECT_THROW(fig.color_by(time), std::invalid_argument);
    EXPECT_FALSE(first.mapped || second.mapped);
    EXPECT_THROW(fig.animate({.time = time}), std::invalid_argument);
    fig.color(orange);
    EXPECT_EQ(first.appearance.color, orange);
    EXPECT_EQ(second.appearance.color, orange);
    auto copy = figure::xy().line(runs);
    EXPECT_EQ(copy.styles().back().appearance.color, gray);
}

TEST(IndependentGroups, MappedSpatialScatterPreservesFields)
{
    auto a = scatter("A", t, x, y, stroke).color_by(time);
    auto b = scatter("B", short_x, short_x, short_x).color_by(series("Time", short_x, "s"));
    const auto clouds = group("Clouds", std::vector{a, b});
    auto fig = figure::xyz().scatter(clouds, {.opacity = .8f}).colorbar().focus({.label = "B", .radius = 1});
    const auto colors = fig.color_axis();
    EXPECT_EQ(colors.label, "Time (s)");
    ASSERT_TRUE(colors.range);
    const auto [lo, hi] = *colors.range;
    EXPECT_EQ(lo, 0);
    EXPECT_EQ(hi, 2);
    const auto &item = fig.styles().back();
    EXPECT_EQ(item.appearance.opacity, .8f);
    EXPECT_TRUE(item.mapped);
    EXPECT_THROW(figure::xy().scatter(clouds), std::invalid_argument);
    EXPECT_THROW(figure::xyz().line(clouds), std::invalid_argument);
    EXPECT_THROW(figure::xy().scatter(time, clouds), std::invalid_argument);
}

TEST(IndependentGroups, RejectInvalidGroupsAtomically)
{
    const auto a = line("A", x, y);
    const auto b = line("B", t, x);
    const auto runs = group("Runs", {a, b});
    EXPECT_THROW(group("Invalid", {a, a}), std::invalid_argument);
    EXPECT_THROW(group("", {a}), std::invalid_argument);
    auto fig = figure::xy().line(b);
    EXPECT_THROW(fig.line(runs), std::invalid_argument);
    EXPECT_EQ(fig.lines().size(), 1u);
    EXPECT_EQ(fig.styles().size(), 1u);
    EXPECT_EQ(fig.lines().front(), b.data());
    auto log = figure::xy().logx();
    EXPECT_THROW(log.line(runs), std::invalid_argument);
    EXPECT_TRUE(log.lines().empty());
    const auto mixed = group("Units", {line("A", x, y).color_by(time), line("B", t, x).color_by(energy)});
    auto plain = figure::xy();
    EXPECT_THROW(plain.line(mixed), std::invalid_argument);
    EXPECT_TRUE(plain.lines().empty());
    plain.line(mixed, {.color = black});
    EXPECT_FALSE(plain.color_axis().range);
}
} // namespace
