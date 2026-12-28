/** @file
 * Verify marker and line appearance inheritance and explicit overrides.
 */
#include "plots/config/style.h"
#include "figure.h"
#include <gtest/gtest.h>
#include <limits>

namespace
{
using namespace plots;

constexpr auto reference =
    style().color(rgb(70, 90, 140)).width(2).opacity(.8f).marker(marker::down, 5).marker_color(black);
static_assert(reference.width() == 2);
static_assert(reference.marker() == marker::down);
static_assert(marker::triangle == marker::up);
constexpr double x[]{0, 1}, y[]{3, 4};

TEST(Style, ReuseAndPartialOverrides)
{
    auto first = figure::xy().line("Reference", x, y).style(reference);
    auto second = figure::xyz()
                      .line("Other", x, y, x)
                      .style(reference)
                      .style(style().opacity(0).marker(marker::square))
                      .color(red);
    const auto &original = first.styles().front().appearance;
    const auto &modified = second.styles().front().appearance;
    first.marker(marker::up);
    EXPECT_EQ(original.marker_size(), 5);
    EXPECT_EQ(original.color(), rgb(70, 90, 140));
    EXPECT_EQ(original.marker(), marker::up);
    EXPECT_EQ(original.opacity(), .8f);
    EXPECT_EQ(modified.opacity(), 0);
    EXPECT_EQ(modified.width(), 2);
    EXPECT_EQ(modified.color(), red);
    EXPECT_EQ(modified.marker(), marker::square);
    EXPECT_EQ(modified.marker_size(), 5);
    EXPECT_EQ(modified.marker_color(), black);
}

TEST(Style, GroupPreservesMemberColorsAndCopiesAppearance)
{
    auto a = series("A", x).color(red);
    auto b = series("B", y).color(blue);
    auto common = style().width(3).marker(marker::plus);
    auto fig = figure::xy().line(series("Time", x), group("Position", {a, b})).style(common);
    common.width(1);
    const auto &first = fig.styles().front().appearance;
    const auto &second = fig.styles().back().appearance;
    EXPECT_EQ(first.color(), red);
    EXPECT_EQ(second.color(), blue);
    EXPECT_EQ(first.width(), 3);
    EXPECT_EQ(second.width(), 3);
    EXPECT_EQ(second.marker(), marker::plus);
}

TEST(Style, OnlyExplicitStrokeColorReplacesMapping)
{
    auto fig = figure::xy().scatter("Samples", x, y).color_by(series("Time", x));
    fig.style(style().opacity(.5f).marker_color(orange));
    const auto &item = fig.styles().front();
    const auto &appearance = item.appearance;
    EXPECT_TRUE(item.mapped);
    fig.style(style().color(gray));
    EXPECT_FALSE(item.mapped);
    EXPECT_EQ(appearance.color(), gray);
    EXPECT_EQ(appearance.marker_color(), orange);
    EXPECT_EQ(appearance.opacity(), .5f);
}

TEST(Style, RejectsInvalidPropertiesBeforeMutation)
{
    auto appearance = reference;
    constexpr auto infinity = std::numeric_limits<float>::infinity();
    constexpr auto nan = std::numeric_limits<float>::quiet_NaN();
    for (float value : {0.f, -1.f, infinity, nan})
    {
        EXPECT_THROW(appearance.width(value), std::invalid_argument);
        EXPECT_THROW(appearance.marker(marker::left, value), std::invalid_argument);
    }
    for (float value : {-.1f, 1.1f, infinity, nan})
    {
        EXPECT_THROW(appearance.opacity(value), std::invalid_argument);
    }
    EXPECT_EQ(appearance.marker(), marker::down);
    EXPECT_EQ(appearance.marker_size(), 5);
    EXPECT_EQ(appearance.width(), 2);
    EXPECT_EQ(appearance.opacity(), .8f);
    EXPECT_THROW(figure::xy().style(appearance), std::invalid_argument);
}
} // namespace
