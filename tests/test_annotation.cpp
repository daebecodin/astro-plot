/** @file
 * Check coordinate anchors, annotation timing and reference geometry.
 */
#include "figure.h"
#include <gtest/gtest.h>

namespace
{
using namespace plots;

template <class Figure, class Label>
concept accepts_annotation = requires(Figure fig, Label label) { fig.annotate(label); };

static_assert(accepts_annotation<figure::builder<2>, annotation<2>>);
static_assert(accepts_annotation<figure::builder<3>, annotation<3>>);
static_assert(!accepts_annotation<figure::builder<2>, annotation<3>>);
static_assert(!accepts_annotation<figure::builder<3>, annotation<2>>);

TEST(Annotation, ReusableStyleAndIndependentLabels)
{
    const auto event =
        text_style().color(white).size(14).opacity(.9f).offset(15, -20).background(black).border(red).arrow();
    auto label = annotation(1, 2, 3, "100% complete", event).from(-1);
    auto fig = figure::xyz().annotate(label).annotate(2, 3, 4, "Other", event);
    label.until(0);
    ASSERT_EQ(fig.annotations().size(), 2u);
    const auto &note = fig.annotations().front();
    const auto &style = note.appearance;
    EXPECT_EQ(note.position, (std::array<double, 3>{1, 2, 3}));
    EXPECT_EQ(note.text, "100% complete");
    EXPECT_FALSE(note.end);
    EXPECT_EQ(style.color(), white);
    EXPECT_EQ(style.size(), 14);
    EXPECT_EQ(style.opacity(), .9f);
    EXPECT_EQ(style.offset(), (std::array<float, 2>{15, -20}));
    EXPECT_EQ(style.background(), black);
    EXPECT_EQ(style.border(), red);
    EXPECT_TRUE(style.has_arrow());
    EXPECT_TRUE(fig.lines().empty());
}

TEST(Annotation, InclusiveScientificTimeBetweenSamples)
{
    const double t[]{-4, -3, 4}, y[]{0, 1, 2};
    const auto label = annotation(-1, 1, "Event").until(1).from(-1);
    auto fig = figure::xy().line("Y", t, y).annotate(label).animate(t, 20);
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
    EXPECT_THROW(annotation(NAN, 2, "Bad"), std::invalid_argument);
    EXPECT_THROW(annotation(1, 2, INFINITY, "Bad"), std::invalid_argument);
    EXPECT_THROW(annotation(1, 2, ""), std::invalid_argument);
    EXPECT_THROW(annotation(1, 2, "A").from(NAN), std::invalid_argument);
    EXPECT_THROW(annotation(1, 2, "A").from(2).until(1), std::invalid_argument);
    EXPECT_THROW(annotation(1, 2, "A").until(1).from(2), std::invalid_argument);
    EXPECT_THROW(figure::xyz().logz().annotate(1, 2, 0, "Bad"), std::invalid_argument);
    EXPECT_THROW(figure::xy().annotate(0, 1, "Bad").logx(), std::invalid_argument);
    EXPECT_THROW(text_style().opacity(NAN), std::invalid_argument);
    EXPECT_THROW(text_style().offset(0, INFINITY), std::invalid_argument);
    EXPECT_THROW(text_style().size(0), std::invalid_argument);
}
} // namespace
