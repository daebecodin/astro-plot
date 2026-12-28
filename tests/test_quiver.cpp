/** @file
 * Check how a vector field stores its time steps, places its arrows and joins the playback.
 */
#include "figure.h"

#include <cmath>
#include <gtest/gtest.h>
#include <limits>
#include <vector>

namespace
{
using namespace plots;

constexpr double nan = std::numeric_limits<double>::quiet_NaN();

/* Two arrows, at x = 0 and x = 10. The second half of u and v is the second time step. */
constexpr double t[]{0, 1}, x[]{0, 10}, y[]{0, 0};
constexpr double u[]{3, 0, 0, -6}, v[]{4, 2, 1, 8};

const detail::arrow_field &field(const figure &fig)
{
    return *fig.styles().back().arrows;
}

/// Return the arrow from its tail to its tip.
std::array<double, 2> direction(const detail::arrow_field &arrows, std::size_t entry)
{
    const auto [tail, tip] = arrows.at(entry).value();
    return {tip[0] - tail[0], tip[1] - tail[1]};
}

TEST(Quiver, ReadsOneTimeStepAfterTheOther)
{
    const auto fig = figure::xy().quiver("Field", t, x, y, u, v, {.longest = 5});
    const auto &arrows = field(fig);
    EXPECT_TRUE(fig.has_arrows());
    EXPECT_FALSE(figure::xy().line("Line", x, y).has_arrows());
    EXPECT_EQ(arrows.count(), 2u);
    EXPECT_EQ(arrows.steps(), 2u);
    EXPECT_EQ(arrows.first(1), 2u);

    const auto [across, up] = direction(arrows, 0);
    EXPECT_DOUBLE_EQ(across, 3);
    EXPECT_DOUBLE_EQ(up, 4);
    const auto second = arrows.at(arrows.first(1) + 1).value();
    EXPECT_EQ(second.tail[0], 10) << "The positions are stored once";
    EXPECT_DOUBLE_EQ(second.tip[0], 7);
    EXPECT_DOUBLE_EQ(second.tip[1], 4);
}

TEST(Quiver, FollowsMovingPositions)
{
    const double path[]{1, 2}, right[]{1, 1}, zero[]{0, 0};
    const auto fig = figure::xy().quiver("Pull", t, path, zero, right, zero, {.longest = 1});
    EXPECT_EQ(field(fig).count(), 1u);
    EXPECT_EQ(field(fig).at(1)->tail[0], 2);
}

TEST(Quiver, ShowsDirectionOrStrength)
{
    const auto length = [](const figure &fig, std::size_t entry) {
        const auto [across, up] = direction(field(fig), entry);
        return std::hypot(across, up);
    };
    const auto equal = figure::xy().quiver("Field", t, x, y, u, v);
    EXPECT_DOUBLE_EQ(length(equal, 0), .5) << "A twentieth of the width of the field";
    EXPECT_DOUBLE_EQ(length(equal, 1), .5);

    const auto scaled = figure::xy().quiver("Field", t, x, y, u, v, {arrow_length::proportional, 2});
    EXPECT_DOUBLE_EQ(length(scaled, 3), 2) << "The strongest arrow of all time steps";
    EXPECT_DOUBLE_EQ(length(scaled, 0), 1);

    const auto [lower, upper] = field(scaled).extent()[0];
    EXPECT_EQ(lower, -2) << "Room for every arrow at any time";
    EXPECT_EQ(upper, 12);
}

TEST(Quiver, ContainersMatchArrays)
{
    struct flat
    {
        double x, y;
    };
    struct spatial
    {
        float x, y, z;
    };
    const std::vector<flat> points{{0, 0}, {10, 0}}, vectors{{3, 4}, {0, 2}, {0, 1}, {-6, 8}};
    const auto arrays = figure::xy().quiver("Field", t, x, y, u, v);
    const auto containers = figure::xy().quiver("Field", t, points, vectors);
    for (std::size_t entry = 0; entry < std::size(u); ++entry)
    {
        EXPECT_EQ(field(arrays).at(entry)->tip, field(containers).at(entry)->tip);
    }

    const std::vector<spatial> origin{{1, 2, 3}}, up{{0, 0, 5}};
    const auto arrow = field(figure::xyz().quiver("Up", origin, up, {.longest = 2})).at(0).value();
    EXPECT_EQ(arrow.tip, (std::array<double, 3>{1, 2, 5}));
    EXPECT_NO_THROW(figure::xy().quiver("Shadow", origin, up, {.longest = 1})) << "A plane ignores z";
}

/** Between two equal masses the pull is exactly zero. A log color scale must accept that. */
TEST(Quiver, SkipsArrowsWithoutDirection)
{
    const double at[]{0, 1, 2}, zero[]{0, 0, 0}, pull[]{1, 0, nan}, strength[]{1, 0, nan};
    const auto fig = figure::xy().quiver("Gravity", at, zero, pull, zero).color_by({"Pull", strength}).logcolor();
    EXPECT_TRUE(field(fig).drawn(0));
    EXPECT_FALSE(field(fig).drawn(1));
    EXPECT_FALSE(field(fig).drawn(2));
    EXPECT_EQ(fig.styles().back().mapped->bounds, (limits{1, 1}));

    EXPECT_NO_THROW(figure::xy().quiver("Still", at, zero, zero, zero, {arrow_length::proportional}));
    const double negative[]{-1, 0, nan};
    EXPECT_THROW(figure::xy().quiver("Gravity", at, zero, pull, zero).color_by({"Pull", negative}).logcolor(),
                 std::invalid_argument);
}

TEST(Quiver, StartsAndSharesThePlayback)
{
    const double path[]{0, 1}, late[]{0, 2}, longer[]{0, 1, 2};
    const auto fig = figure::xy().line("Orbit", path, path).quiver("Gravity", t, x, y, u, v);
    EXPECT_EQ(fig.times().size(), 2u);
    EXPECT_EQ(fig.duration(), detail::playback_seconds);
    EXPECT_EQ(figure::xy().quiver("Gravity", t, x, y, u, v).animate(t, 3).duration(), 3);
    EXPECT_NO_THROW(matrix({fig, fig}).animate());

    const auto still = figure::xy().line("Path", longer, longer).quiver("Wind", x, y, x, y).animate(longer);
    EXPECT_EQ(field(still).first(2), 0u) << "Arrows with one time step stand still";
    EXPECT_TRUE(figure::xy().quiver("Wind", x, y, x, y).times().empty());

    auto clocked = figure::xy().line("Orbit", path, path).animate(t);
    EXPECT_THROW(clocked.quiver("Gravity", late, x, y, u, v), std::invalid_argument);
    EXPECT_THROW(clocked.line("Longer", longer, longer), std::invalid_argument);
    auto unclocked = figure::xy().line("Longer", longer, longer);
    EXPECT_THROW(unclocked.quiver("Gravity", t, x, y, u, v), std::invalid_argument);
    EXPECT_EQ(unclocked.lines().size(), 1u) << "A rejected field leaves the figure unchanged";
    EXPECT_TRUE(unclocked.times().empty());
}

TEST(Quiver, RejectsWhatItCannotDraw)
{
    const double three[]{1, 2, 3}, one[]{1}, missing[]{nan, nan};
    const auto flat = [] { return figure::xy().quiver("Field", x, y, x, x); };
    EXPECT_THROW(figure::xy().quiver("Field", x, y, three, three), std::invalid_argument);
    EXPECT_THROW(figure::xy().quiver("Field", t, x, y, three, three), std::invalid_argument);
    EXPECT_THROW(figure::xy().quiver("Field", x, y, x, three), std::invalid_argument);
    EXPECT_THROW(figure::xy().quiver("", x, y, x, x), std::invalid_argument);
    EXPECT_THROW(figure::xy().quiver("Field", missing, missing, x, x), std::invalid_argument);
    EXPECT_THROW(figure::xy().quiver("Field", one, one, one, one), std::invalid_argument) << "No width, no length";
    EXPECT_NO_THROW(figure::xy().quiver("Field", one, one, one, one, {.longest = 1}));
    EXPECT_THROW(figure::xy().quiver("Field", x, y, x, x, {.longest = -1}), std::invalid_argument);

    EXPECT_THROW(flat().logx(), std::invalid_argument);
    EXPECT_THROW(flat().symlogy(), std::invalid_argument);
    EXPECT_THROW(figure::xy().logx().quiver("Field", x, y, x, x), std::invalid_argument);
    EXPECT_THROW(flat().marker(marker::star), std::invalid_argument);
    EXPECT_THROW(flat().style(style().pattern(pattern::dashed)), std::invalid_argument);
    EXPECT_THROW(flat().size_by({"Size", x}), std::invalid_argument);
    EXPECT_THROW(flat().focus("Field", 1), std::invalid_argument);
    EXPECT_THROW(flat().color_by({"Pull", three}), std::invalid_argument);
}
} // namespace
