/** @file
 * Verify immutable series storage, labels and sample alignment.
 */
#include "figure.h"
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace
{
using plots::figure;
using plots::series;

constexpr double t[]{-1, 0, 2};
constexpr double e[]{3, 4, 5};

TEST(Series, PreservesMetadataAndDoublePrecision)
{
    constexpr double input[]{1.0 + std::numeric_limits<double>::epsilon(), std::numeric_limits<double>::lowest()};
    const series energy("Kinetic energy", input, "J");
    const auto [name, unit] = energy.labels();
    EXPECT_EQ(&name, &energy.name());
    EXPECT_EQ(&unit, &energy.unit());
    EXPECT_EQ(energy.name(), "Kinetic energy");
    EXPECT_EQ(energy.unit(), "J");
    EXPECT_EQ(energy.size(), 2u);
    EXPECT_EQ(energy.values()[0], input[0]);
    EXPECT_EQ(energy.values()[1], input[1]);
    static_assert(std::same_as<decltype(energy.values()), std::span<const double>>);
}

template <class T>
concept can_set_color = requires(T item) { std::forward<T>(item).color(plots::red); };

/// Named objects chain by reference, temporaries by value, and const objects not at all.
static_assert(std::same_as<decltype(std::declval<series &>().color(plots::red)), series &>);
static_assert(std::same_as<decltype(std::declval<series>().color(plots::red)), series>);
static_assert(!can_set_color<const series &>);
static_assert(!can_set_color<const series>);
/// Reading the color works on any of them.
static_assert(std::same_as<decltype(std::declval<const series &>().color()), std::optional<plots::rgb>>);

TEST(Series, ColorChainsOnNamedAndTemporarySeries)
{
    series energy("Energy", e, "J");
    const auto *samples = energy.values().data();
    EXPECT_EQ(&energy.color(plots::red).color(plots::blue), &energy);
    EXPECT_EQ(energy.color(), plots::blue);

    /* A temporary hands its shared samples over, so the values are not copied. */
    const auto moved = std::move(energy).color({1, 2, 3});
    EXPECT_EQ(moved.color(), plots::rgb(1, 2, 3));
    EXPECT_EQ(moved.values().data(), samples);
    EXPECT_EQ(moved.name(), "Energy");
    EXPECT_EQ(moved.unit(), "J");

    /* The result outlives the temporary it came from. */
    const auto &extended = series("Kinetic", e).color(plots::red);
    EXPECT_EQ(extended.name(), "Kinetic");
    EXPECT_EQ(extended.values().back(), e[2]);
}

TEST(Series, MovedVectorKeepsItsBuffer)
{
    std::vector<double> values{1, 2, 3};
    const auto *buffer = values.data();
    const series energy("Energy", std::move(values), "J");
    EXPECT_EQ(energy.values().data(), buffer);
    EXPECT_EQ(energy.size(), 3u);
    EXPECT_EQ(energy.unit(), "J");

    std::vector<double> more{4, 5};
    const auto *styled = more.data();
    const series red("Red", std::move(more), plots::style{.color = plots::red});
    EXPECT_EQ(red.values().data(), styled);
    EXPECT_EQ(red.color(), plots::red);
    EXPECT_TRUE(red.unit().empty());

    EXPECT_TRUE(series("Empty", std::vector<double>{}).empty());
}

/// Every other kind of input still copies, and leaves the caller's samples unchanged.
TEST(Series, OtherInputsStillCopy)
{
    std::vector<double> named{1, 2, 3};
    const std::vector<double> constant{1, 2, 3};
    constexpr std::array array{1., 2., 3.};
    const double raw[]{1, 2, 3};
    const auto ink = plots::style{.color = plots::blue};
    for (const auto &item : {series("named", named), series("named", named, "s", ink), series("named", named, ink),
                             series("constant", constant), series("span", plots::samples(named), ink),
                             series("array", array), series("raw", raw, "s"),
                             series("pointers", {raw, raw + 3}), series("pointer and size", {raw, 3}, "s")})
    {
        const auto values = item.values();
        EXPECT_TRUE(std::ranges::equal(values, array)) << item.name();
        EXPECT_NE(values.data(), named.data()) << item.name();
        EXPECT_NE(values.data(), constant.data()) << item.name();
    }
    EXPECT_EQ(named, constant);
}

TEST(Series, OwnsInputAfterCallerMutationAndDestruction)
{
    const auto fig = [] {
        double input[]{1, 2, 3};
        const series time("Time", input, "s");
        input[0] = 99;
        return figure::xy().line(time, series("Energy", std::vector<double>{4, 5, 6})).animate({.time = time});
    }();
    const auto &[label, x, y, z] = *fig.lines().front();
    EXPECT_EQ(label, "Energy");
    EXPECT_EQ(x.unit(), "s");
    EXPECT_EQ(x.front(), 1);
    EXPECT_EQ(y.values().back(), 6);
    EXPECT_TRUE(z.empty());
    EXPECT_EQ(fig.times().front(), 1);
}

TEST(Series, SharesOneTimeBufferAcrossSeriesPlaybackAndFigures)
{
    const series time("Time", t, "s");
    const series kinetic("Kinetic", e, "J");
    auto fig = figure::xy()
                   .line(time, kinetic)
                   .line(time, series("Potential", e))
                   .line(time, series("Total", e))
                   .animate({.time = time});
    const auto other = figure::xy().line(time, kinetic);
    for (const auto &line : fig.lines())
    {
        EXPECT_EQ(line->x.values().data(), time.values().data());
    }
    EXPECT_EQ(fig.times().data(), time.values().data());
    const auto &line = *fig.lines().front();
    EXPECT_EQ(other.lines().front()->y.values().data(), kinetic.values().data());
    EXPECT_EQ(line.y.name(), kinetic.name());
    EXPECT_EQ(line.y.unit(), kinetic.unit());
}

TEST(Series, KeepsCartesianOrderAndFocusInThreeDimensions)
{
    constexpr double z[]{8, 9, 10};
    auto fig = figure::xyz().line(series("X", t), series("Y", e), series("Z", z)).focus({.label = "Z", .radius = 2});
    const auto [xs, ys, zs] = fig.lines().front()->coordinates();
    EXPECT_EQ(xs.front(), -1);
    EXPECT_EQ(ys.front(), 3);
    EXPECT_EQ(zs.front(), 8);
    ASSERT_TRUE(fig.focus());
    EXPECT_EQ(fig.focus()->index, 0u);
}

TEST(Series, RejectsInvalidShapesLabelsAndClocksWithoutChangingFigure)
{
    constexpr double two[]{1, 2};
    const series time("Time", t), energy("Energy", e), short_data("Short", two);
    auto fig = figure::xy().line(time, energy).animate({.time = time});
    EXPECT_THROW(fig.line(time, short_data), std::invalid_argument);
    EXPECT_THROW(fig.line(time, energy), std::invalid_argument);
    EXPECT_THROW(fig.line(time, series("", e)), std::invalid_argument);
    EXPECT_THROW(figure::xyz().line(time, energy, short_data), std::invalid_argument);
    EXPECT_THROW(fig.animate({.time = short_data}), std::invalid_argument);
    EXPECT_THROW(fig.animate({.time = {}}), std::invalid_argument);
    EXPECT_EQ(fig.lines().size(), 1u);
    EXPECT_EQ(fig.times().data(), time.values().data());
}
} // namespace

TEST(Series, TooltipSamples)
{
    constexpr double x[]{1, 2}, y[]{3, 4}, t[]{10, 20};
    auto fig = plots::figure::xy().line("A", x, y).tooltip(plots::series("Time", t, "s"));
    EXPECT_THROW(fig.tooltip(plots::series("Time", plots::samples(t, 1))), std::invalid_argument);
    const auto &ink = fig.styles().front().appearance;
    ASSERT_NE(ink.tooltip(), nullptr);
    EXPECT_EQ(ink.tooltip()->values()[1], 20);
}

/** Gaps and infinities are left out, and a list without a usable value still has a safe result. */
TEST(Samples, RangesIgnoreGapsAndInfinities)
{
    using namespace plots::detail;
    constexpr double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double values[]{nan, 3, -inf, -2, inf}, unusable[]{nan, inf, -1};
    auto bounds = empty_range;
    extend_finite(bounds, values);
    EXPECT_EQ(bounds.lower, -2);
    EXPECT_EQ(bounds.upper, 3);
    EXPECT_EQ(largest_or_one(values), 3);
    EXPECT_EQ(largest_or_one(unusable), 1);
}

/** A flat dataset has no z, so it lies in the plane z = 0. */
TEST(Samples, ReadsOnePointInTheOrderXYZ)
{
    constexpr double x[]{1, 2}, y[]{3, 4}, z[]{5, 6};
    EXPECT_EQ(plots::detail::sample_at({x, y, z}, 1), (std::array<double, 3>{2, 4, 6}));
    EXPECT_EQ(plots::detail::sample_at({x, y, {}}, 1), (std::array<double, 3>{2, 4, 0}));
}
