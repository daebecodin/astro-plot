/** @file
 * Check dash continuity, clipping and interpolation in plot coordinates.
 */
#include "backend/stroke.h"
#include "figure.h"
#include <gtest/gtest.h>

namespace
{
using namespace plots;

template <class T>
concept accepts_custom = requires(T s) { s.pattern({1, 2, 3, 4}); };
static_assert(!accepts_custom<style>);

TEST(Stroke, PresetsHavePositiveInkGapPairs)
{
    for (auto preset :
         {pattern::dashed, pattern::dotted, pattern::dashdot, pattern::dashdotdot, pattern::short_dash,
          pattern::long_dash, pattern::dense_dash, pattern::dense_dot, pattern::loose_dash, pattern::loose_dot})
    {
        const auto steps = detail::lengths(preset);
        ASSERT_FALSE(steps.empty());
        EXPECT_EQ(steps.size() % 2, 0u);
        for (int length : steps)
        {
            EXPECT_GT(length, 0);
        }
        detail::stroke path(preset);
        int period = 0;
        for (int n : steps)
        {
            period += n;
        }
        int pos = 0;
        std::size_t index = 0;
        path.edge(period, 0, 1, [&](double a, double b) {
            ASSERT_LT(index, steps.size());
            EXPECT_NEAR(a * period, pos, 1e-10);
            EXPECT_NEAR(b * period, pos + steps[index], 1e-10);
            pos += steps[index] + steps[index + 1];
            index += 2;
        });
        EXPECT_EQ(index, steps.size());
    }
}

TEST(Stroke, PhaseSurvivesVerticesAndClipping)
{
    detail::stroke path(pattern::dashed);
    std::vector<std::pair<double, double>> intervals;
    const auto record = [&](double a, double b) { intervals.emplace_back(a, b); };
    path.edge(6, 0, 1, record);
    path.edge(0, 0, 1, record);
    path.edge(8, 0, 1, record);
    ASSERT_EQ(intervals.size(), 3u);
    EXPECT_EQ(intervals[0], std::pair(0., 1.));
    EXPECT_EQ(intervals[1], std::pair(0., .25));
    EXPECT_EQ(intervals[2], std::pair(.75, 1.));
    intervals.clear();
    path.edge(12000000006., 0, 0, record);
    path.edge(8, 0, 1, record);
    ASSERT_EQ(intervals.size(), 1u);
    EXPECT_EQ(intervals[0], std::pair(.5, 1.));
    path.edge(NAN, 0, 0, record);
    path.edge(16, .25, .75, record);
    EXPECT_EQ(intervals.back(), std::pair(.25, .5));
}

TEST(Stroke, ReversedClippingAndLogInterpolation)
{
    double first = 0, last = 1;
    EXPECT_TRUE(detail::clip_axis(30, -10, 0, 20, first, last));
    EXPECT_EQ(first, .25);
    EXPECT_EQ(last, .75);
    EXPECT_FALSE(detail::clip_axis(30, 30, 0, 20, first, last));
    EXPECT_NEAR(detail::interpolate(1, 100, .5, plots::scale::logarithmic), 10., 1e-12);
    EXPECT_EQ(detail::interpolate(1, 100, .5, plots::scale::linear), 50.5);
    int count = 0;
    const auto visit = [&](double, double) { ++count; };
    detail::stroke(pattern::none).edge(10, 0, 1, visit);
    EXPECT_EQ(count, 0);
    detail::stroke(pattern::solid).edge(10, 0, 1, visit);
    EXPECT_EQ(count, 1);
}

TEST(Markers, ReusableOptionsMergeIndependently)
{
    constexpr auto options = style()
                                 .pattern(pattern::dashdot)
                                 .marker(marker::star, 5)
                                 .marker_fill(white)
                                 .marker_edge(blue)
                                 .marker_width(1.5f)
                                 .marker_opacity(.8f)
                                 .marker_every(10)
                                 .marker_offset(2);
    static_assert(options.marker() == marker::star);
    auto local = options;
    local.apply(style().pattern(pattern::none).marker_offset(0).marker_opacity(0).hollow());
    EXPECT_EQ(local.pattern(), pattern::none);
    EXPECT_EQ(local.marker_fill(), white);
    EXPECT_EQ(local.marker_edge(), blue);
    EXPECT_EQ(local.marker_every(), 10);
    EXPECT_EQ(local.marker_offset(), 0);
    EXPECT_EQ(local.marker_opacity(), 0);
    EXPECT_EQ(local.marker_width(), 1.5f);
    EXPECT_TRUE(local.is_hollow());
    local.marker_fill(red);
    EXPECT_FALSE(local.is_hollow());
    local.marker_color(gray);
    EXPECT_EQ(local.marker_fill(), gray);
    EXPECT_EQ(local.marker_edge(), gray);
    EXPECT_EQ(options.marker_offset(), 2);
}

TEST(Markers, InvalidSamplingAndAppearance)
{
    EXPECT_THROW(style().marker_every(0), std::invalid_argument);
    EXPECT_THROW(style().marker_every(-1), std::invalid_argument);
    EXPECT_THROW(style().marker_offset(-1), std::invalid_argument);
    EXPECT_THROW(style().marker_width(INFINITY), std::invalid_argument);
    EXPECT_THROW(style().marker_width(0), std::invalid_argument);
    EXPECT_THROW(style().marker_opacity(NAN), std::invalid_argument);
    EXPECT_THROW(style().marker_opacity(1.1f), std::invalid_argument);
}
} // namespace
