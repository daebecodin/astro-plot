/** @file
 * Check series label inheritance, unit compatibility and logarithmic limits.
 */
#include "figure.h"
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <string>

namespace
{
using namespace plots;
constexpr double t[]{0, 1, 3};
constexpr double k[]{2, 3, 2};
constexpr double u[]{-5, -6, -5};
const series clock_data("Time", t, "s");
const series kinetic("Kinetic", k, "J");
const series potential("Potential", u, "J");

template <typename T>
concept has_z = requires(T f) { f.zlabel("Z").zlim(1, 2).logz(); };
template <typename T>
concept has_group = requires(T f, const group &g) { f.line(clock_data, g); };
template <typename T>
concept has_loglog = requires(T f) { f.loglog(); };

using flat = decltype(figure::xy());
using spatial = decltype(figure::xyz());
static_assert(!has_z<flat> && has_z<spatial>);
static_assert(has_group<flat> && !has_group<spatial>);
static_assert(has_loglog<flat> && !has_loglog<spatial>);

/// Read the resolved label without copying the axis.
const auto &axis_label(const axis &settings)
{
    return settings.label;
}

/// Read the active transform for one coordinate.
scale axis_scale(const axis &settings)
{
    return settings.scaling;
}

TEST(Group, SharedAxisSeparateLegendsAndPlayback)
{
    auto energy = group("Energy", {kinetic, potential});
    auto fig =
        figure::xy().line(clock_data, energy).animate({.time = clock_data}).focus({.label = "Potential", .radius = 2});
    EXPECT_EQ(fig.title(), "Energy vs Time");
    EXPECT_EQ(axis_label(fig.xaxis()), "Time (s)");
    EXPECT_EQ(axis_label(fig.yaxis()), "Energy (J)");
    ASSERT_EQ(fig.lines().size(), 2u);
    const auto &first = *fig.lines()[0];
    const auto &second = *fig.lines()[1];
    ASSERT_TRUE(fig.focus());
    EXPECT_EQ(first.label, "Kinetic");
    EXPECT_EQ(second.label, "Potential");
    EXPECT_EQ(fig.focus()->index, 1u);
    EXPECT_EQ(second.y.values().data(), potential.values().data());
    EXPECT_EQ(first.x.values().data(), fig.times().data());
    EXPECT_EQ(second.x.values().data(), fig.times().data());
}

TEST(Group, ReferenceAndManualOverridesInEitherOrder)
{
    const group energy("Energy", {kinetic, potential});
    const series ref("Reference", k, "J");
    auto a = figure::xy().line(clock_data, ref).line(clock_data, energy);
    auto b = figure::xy().line(clock_data, energy).line(clock_data, ref);
    EXPECT_EQ(axis_label(a.yaxis()), "Energy (J)");
    EXPECT_EQ(axis_label(b.yaxis()), axis_label(a.yaxis()));
    auto c = figure::xy().title("Custom").ylabel("E").line(clock_data, energy).xlabel("t");
    EXPECT_EQ(c.title(), "Custom");
    EXPECT_EQ(axis_label(c.yaxis()), "E");
    EXPECT_EQ(axis_label(c.xaxis()), "t");
}

TEST(Group, RejectsInvalidMembersAndRollsBackOnConflict)
{
    constexpr double one[]{1};
    EXPECT_THROW(group("Empty", {}), std::invalid_argument);
    EXPECT_THROW(group("", {kinetic}), std::invalid_argument);
    EXPECT_THROW(group("Energy", {kinetic, kinetic}), std::invalid_argument);
    EXPECT_THROW(group("Energy", {kinetic, clock_data}), std::invalid_argument);
    EXPECT_THROW(group("Energy", {kinetic, series("Other", one, "J")}), std::invalid_argument);
    auto fig = figure::xy().line(clock_data, potential);
    EXPECT_THROW(fig.line(clock_data, group("Energy", {kinetic, potential})), std::invalid_argument);
    EXPECT_EQ(fig.lines().size(), 1u);
    EXPECT_EQ(axis_label(fig.yaxis()), "Potential (J)");
    EXPECT_EQ(fig.title(), "Potential vs Time");
}

TEST(Axes, SingleSeriesAndUngroupedFallbacks)
{
    auto fig = figure::xy().line(clock_data, kinetic);
    EXPECT_EQ(fig.title(), "Kinetic vs Time");
    EXPECT_EQ(axis_label(fig.yaxis()), "Kinetic (J)");
    fig.line(clock_data, potential);
    EXPECT_EQ(axis_label(fig.yaxis()), "J");
    EXPECT_TRUE(fig.title().empty());
    EXPECT_THROW(fig.line(clock_data, series("Other", k, "kJ")), std::invalid_argument);
    const auto raw = figure::xyz().line("Path", t, k, u);
    EXPECT_EQ(axis_label(raw.xaxis()), "X");
    EXPECT_EQ(axis_label(raw.yaxis()), "Y");
    EXPECT_EQ(axis_label(raw.zaxis()), "Z");
}

TEST(Axes, ThreeDimensionalLimitsAndScaling)
{
    auto fig = figure::xyz().xlim(-1, 4).ylim(-7, 1).zlim(1, 5).line("Curve", t, u, k).zlabel("Height").fit().logz();
    ASSERT_TRUE(fig.xaxis().range && fig.yaxis().range);
    EXPECT_EQ(fig.xaxis().range->lower, -1);
    EXPECT_EQ(fig.yaxis().range->upper, 1);
    EXPECT_EQ(fig.zaxis().label, "Height");
    EXPECT_EQ(fig.zaxis().scaling, scale::logarithmic);
    EXPECT_TRUE(fig.auto_fit());
    EXPECT_THROW(fig.equal(), std::invalid_argument);
    EXPECT_TRUE(figure::xy().equal().line("Orbit", k, u).equal_scale());
}

/** The message must name the setting that blocks a log scale, because the settings menu shows it. */
TEST(Axes, LogScaleErrorsNameTheCause)
{
    const auto reason = [](auto fig) -> std::string {
        try
        {
            fig.logx();
        }
        catch (const std::invalid_argument &error)
        {
            return error.what();
        }
        return "accepted";
    };
    EXPECT_EQ(reason(figure::xy()), "accepted");
    EXPECT_EQ(reason(figure::xy().logx().logx()), "accepted");
    EXPECT_EQ(reason(figure::xy().equal()), "Equal scaling and endpoint focus require linear axes");
    EXPECT_EQ(reason(figure::xy().xlim(0, 1)), "Log axes require positive limits");
    EXPECT_EQ(reason(figure::xy().line("Zero", t, k)), "Log axes require finite positive samples");
    EXPECT_EQ(reason(figure::xy().annotate({.text = "Origin", .x = 0, .y = 1})),
              "Log axes require positive annotation coordinates");
    EXPECT_EQ(reason(figure::xy().vline({.at = 0})), "Log axes require positive reference values");
    EXPECT_EQ(reason(figure::xy().hline({.at = 0})), "accepted");
    EXPECT_EQ(reason(figure::xy().xticks({.at = {0, 1}})), "Log axes require positive ticks");
    EXPECT_EQ(reason(figure::xy().xbounds(0, 1)), "Log axes require positive zoom bounds");
}

TEST(Axes, RejectsInvalidLimitsAndLogDataInEitherOrder)
{
    auto fig = figure::xy().line("Signed", k, u);
    EXPECT_THROW(fig.xlim(1, 1), std::invalid_argument);
    EXPECT_THROW(fig.ylim(2, 1), std::invalid_argument);
    EXPECT_THROW(fig.ylim(1, std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(fig.loglog(), std::invalid_argument);
    EXPECT_EQ(axis_scale(fig.xaxis()), scale::linear);
    EXPECT_THROW(fig.xlim(0, 1).logx(), std::invalid_argument);
    EXPECT_THROW(figure::xy().logy().ylim(0, 2), std::invalid_argument);
    EXPECT_THROW(figure::xy().logx().line("Zero", t, k), std::invalid_argument);
    EXPECT_THROW(figure::xy().equal().logy(), std::invalid_argument);
    auto positive = figure::xy().line("Positive", k, k).loglog();
    EXPECT_EQ(axis_scale(positive.xaxis()), scale::logarithmic);
    EXPECT_EQ(axis_scale(positive.yaxis()), scale::logarithmic);
    EXPECT_THROW(positive.focus({.label = "Positive", .radius = 1}), std::invalid_argument);
}
} // namespace
