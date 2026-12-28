/** @file
 * Check coordinate anchors, annotation timing and reference geometry.
 */
#include "figure.h"
#include <gtest/gtest.h>

namespace
{
using namespace plots;

template <class Figure, class Label>
concept accepts_note = requires(Figure fig, Label label) { fig.annotate(label); };

static_assert(accepts_note<figure::builder<2>, note<2>>);
static_assert(accepts_note<figure::builder<3>, note<3>>);
static_assert(!accepts_note<figure::builder<2>, note<3>>);
static_assert(!accepts_note<figure::builder<3>, note<2>>);

TEST(Annotation, ReusableStyleAndIndependentLabels)
{
    const text_style event{.color = white,
                           .background = black,
                           .border = red,
                           .size = 14,
                           .offset = {15, -20},
                           .opacity = .9f,
                           .arrow = true};
    note<3> label{.text = "100% complete", .x = 1, .y = 2, .z = 3, .from = -1, .style = event};
    auto fig = figure::xyz().annotate(label).annotate({.text = "Other", .x = 2, .y = 3, .z = 4, .style = event});
    label.until = 0;
    ASSERT_EQ(fig.annotations().size(), 2u);
    const auto &note = fig.annotations().front();
    const auto &style = note.appearance;
    EXPECT_EQ(note.position, (std::array<double, 3>{1, 2, 3}));
    EXPECT_EQ(note.text, "100% complete");
    EXPECT_FALSE(note.end);
    EXPECT_EQ(style.color, white);
    EXPECT_EQ(style.size, 14);
    EXPECT_EQ(style.opacity, .9f);
    EXPECT_EQ(style.offset, (std::array<float, 2>{15, -20}));
    EXPECT_EQ(style.background, black);
    EXPECT_EQ(style.border, red);
    EXPECT_TRUE(style.arrow);
    EXPECT_TRUE(fig.lines().empty());
}

TEST(Annotation, InclusiveScientificTimeBetweenSamples)
{
    const double t[]{-4, -3, 4}, y[]{0, 1, 2};
    const note<2> label{.text = "Event", .x = -1, .y = 1, .from = -1, .until = 1};
    auto fig = figure::xy().line("Y", t, y).annotate(label).animate({.time = t, .seconds = 20});
    const auto &event = fig.annotations().front();
    EXPECT_TRUE(event.visible(std::nullopt));
    EXPECT_FALSE(event.visible(fig.time_at(.25)));
    EXPECT_TRUE(event.visible(fig.time_at(.375)));
    EXPECT_TRUE(event.visible(fig.time_at(.625)));
    EXPECT_FALSE(event.visible(fig.time_at(.75)));
    EXPECT_EQ(fig.visible(.375), fig.visible(.75));
}

TEST(Annotation, RejectsInvalidLabelsAndStyles)
{
    const auto rejects = [](note<2> text) {
        EXPECT_THROW(figure::xy().annotate(text), std::invalid_argument) << text.text;
    };
    rejects({.text = "Not a number", .x = NAN, .y = 2});
    rejects({.text = "No y", .x = 1});
    rejects({.text = "", .x = 1, .y = 2});
    rejects({.text = "No start", .x = 1, .y = 2, .from = NAN});
    rejects({.text = "Ends too early", .x = 1, .y = 2, .from = 2, .until = 1});
    rejects({.text = "Opacity", .x = 1, .y = 2, .style = {.opacity = NAN}});
    rejects({.text = "Offset", .x = 1, .y = 2, .style = {.offset = {0, INFINITY}}});
    rejects({.text = "Size", .x = 1, .y = 2, .style = {.size = 0}});
    rejects({.text = "Angle", .x = 1, .y = 2, .style = {.angle = NAN}});
    EXPECT_THROW(figure::xyz().annotate({.text = "No z", .x = 1, .y = 2}), std::invalid_argument);
    EXPECT_THROW(figure::xyz().logz().annotate({.text = "Bad", .x = 1, .y = 2, .z = 0}), std::invalid_argument);
    EXPECT_THROW(figure::xy().annotate({.text = "Bad", .x = 0, .y = 1}).logx(), std::invalid_argument);
}
} // namespace
