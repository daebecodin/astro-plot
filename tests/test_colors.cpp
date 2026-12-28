/** @file
 * Check RGB validation, scalar mapping and color axis bounds.
 */
#include "figure.h"
#include <gtest/gtest.h>

namespace
{
using namespace plots;
constexpr double t[]{0, 1, 2}, x[]{1, 2, 4}, y[]{-5, 3, 1};
const series time("Time", t, "s"), speed("Speed", x, "m/s");

template <class Builder, class... Args>
concept accepts_scatter = requires(Builder fig, Args... args) {
    { fig.scatter(args...) } -> std::same_as<Builder &>;
};

static_assert(accepts_scatter<figure::builder<2>, series, group>);
static_assert(!accepts_scatter<figure::builder<2>, series, series, series>);
static_assert(accepts_scatter<figure::builder<3>, series, series, series>);
static_assert(!accepts_scatter<figure::builder<3>, const char *, samples, samples>);
static_assert(rgb(255, 0, 0) == red);

TEST(Colors, GroupDefaultsAndLocalOverrides)
{
    constexpr auto custom = rgb(23, 120, 255);
    const auto a = series("A", x, "m").color(custom);
    const auto b = series("B", y, "m").color(blue);
    auto original = figure::xy().line("base", t, x).scatter(time, group("Position", {a, b}));
    auto copy = original;
    copy.color_by(speed).color(orange).style({.marker = marker::diamond, .marker_size = 5});
    const auto &[kind, base, mapped, arrows] = copy.styles().front();
    EXPECT_EQ(kind, detail::primitive::line);
    EXPECT_FALSE(base.color || mapped || base.marker);
    for (std::size_t i : {1u, 2u})
    {
        const auto &[type, appearance, field, vectors] = copy.styles()[i];
        EXPECT_EQ(type, detail::primitive::scatter);
        EXPECT_EQ(appearance.color, orange);
        EXPECT_FALSE(field);
        EXPECT_EQ(appearance.marker, marker::diamond);
        EXPECT_EQ(appearance.marker_size, 5);
        const auto &inherited = original.styles()[i].appearance;
        EXPECT_EQ(inherited.color, i == 1 ? custom : blue);
        EXPECT_EQ(copy.lines()[i], original.lines()[i]);
    }
    EXPECT_EQ(a.color(), custom);
    EXPECT_EQ(b.color(), blue);
}

TEST(Colors, OneRangeAcrossMappedItemsAndAllFrames)
{
    auto fig = figure::xyz()
                   .scatter("A", t, x, y)
                   .color(red)
                   .color_by(speed)
                   .line("B", x, y, t)
                   .color_by(series("Speed", y, "m/s"))
                   .colormap(inferno)
                   .colorbar()
                   .animate({.time = time});
    const auto mapped = fig.color_axis();
    EXPECT_EQ(mapped.label, "Speed (m/s)");
    ASSERT_TRUE(mapped.range);
    const auto [lo, hi] = *mapped.range;
    EXPECT_EQ(lo, -5);
    EXPECT_EQ(hi, 4);
    EXPECT_TRUE(fig.has_colorbar());
    EXPECT_EQ(fig.colormap(), inferno);
    fig.color(blue);
    const auto remaining = fig.color_axis();
    ASSERT_TRUE(remaining.range);
    const auto [lower, upper] = *remaining.range;
    EXPECT_EQ(lower, 1);
    EXPECT_EQ(upper, 4);
    fig.clim(0, 2);
    const auto fixed = fig.color_axis();
    ASSERT_TRUE(fixed.range);
    EXPECT_EQ(detail::normalize(-1, *fixed.range), 0);
    EXPECT_EQ(detail::normalize(1, *fixed.range), .5f);
    EXPECT_EQ(detail::normalize(4, *fixed.range), 1);
}

TEST(Colors, ConstantFieldAndExtremeLimits)
{
    const double zero[]{0};
    auto fig = figure::xy().scatter("A", zero, zero).color_by(series("Time", zero));
    const auto mapped = fig.color_axis();
    ASSERT_TRUE(mapped.range);
    EXPECT_EQ(detail::normalize(0, *mapped.range), .5f);
    constexpr auto max = std::numeric_limits<double>::max();
    EXPECT_EQ(detail::normalize(0, {-max, max}), .5f);
}

TEST(Colors, RejectsInvalidStylesWithoutChangingMapping)
{
    const double short_data[]{1}, invalid[]{1, NAN, 2};
    EXPECT_THROW(rgb(-1, 0, 0), std::invalid_argument);
    EXPECT_THROW(rgb(0, 256, 0), std::invalid_argument);
    EXPECT_THROW(figure::xy().color(red), std::invalid_argument);
    EXPECT_THROW(figure::xy().color_by(speed), std::invalid_argument);
    auto fig = figure::xy().line("A", t, x).color_by(speed).scatter("B", t, y).color(blue);
    EXPECT_THROW(fig.style({.marker = marker::circle, .marker_size = 0}), std::invalid_argument);
    EXPECT_THROW(fig.clim(1, 1), std::invalid_argument);
    EXPECT_THROW(fig.clim(1, INFINITY), std::invalid_argument);
    EXPECT_THROW(fig.color_by(time), std::invalid_argument);
    EXPECT_THROW(fig.color_by(series("Speed", short_data, "m/s")), std::invalid_argument);
    EXPECT_THROW(fig.color_by(series("Speed", invalid, "m/s")), std::invalid_argument);
    const auto &item = fig.styles().back();
    EXPECT_EQ(item.appearance.color, blue);
    EXPECT_FALSE(item.mapped || item.appearance.marker);
}
/// Equal ratios cover equal distances on a logarithmic scale.
TEST(Colors, NormalizeFollowsTheSelectedScale)
{
    using plots::scale, plots::detail::normalize;
    EXPECT_FLOAT_EQ(normalize(10, {1, 100}, scale::logarithmic), .5f);
    EXPECT_FLOAT_EQ(normalize(10, {1, 100}, scale::linear), 9.f / 99);
    EXPECT_EQ(normalize(.1, {1, 100}, scale::logarithmic), 0.f);
    EXPECT_EQ(normalize(1000, {1, 100}, scale::logarithmic), 1.f);
}

/// A label omits the parentheses when there is no unit.
TEST(Colors, LabelsIncludeAvailableUnits)
{
    EXPECT_EQ(plots::detail::label_with_unit("Energy", "J"), "Energy (J)");
    EXPECT_EQ(plots::detail::label_with_unit("Eccentricity", ""), "Eccentricity");
}

/// An empty range takes the first value, then only ever grows.
TEST(Colors, RangesGrowToIncludeValues)
{
    limits range = detail::empty_range;
    EXPECT_GT(range.lower, range.upper);
    detail::extend(range, 3);
    EXPECT_EQ(range, (limits{3, 3}));
    detail::extend(range, {1, 2});
    EXPECT_EQ(range, (limits{1, 3}));
    detail::extend(range, 2);
    EXPECT_EQ(range, (limits{1, 3}));
}
} // namespace
