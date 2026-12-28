/** @file
 * Verify that a list of settings produces the same mask as separate if statements.
 */
#include "detail/flags.h"

#include <gtest/gtest.h>

namespace
{
using plots::detail::combine_flags;

enum window_flags
{
    no_title = 1 << 0,
    no_legend = 1 << 1,
    no_inputs = 1 << 2,
    canvas_only = no_title | no_legend /**< ImPlot also has flags made of several bits. */
};

static_assert(combine_flags({}) == 0);
static_assert(combine_flags({{false, no_title}, {false, no_inputs}}) == 0);
static_assert(combine_flags({{true, no_title}, {false, no_legend}, {true, no_inputs}}) == (no_title | no_inputs));

TEST(Flags, MatchSeparateIfStatementsForEverySetting)
{
    for (const bool title : {false, true})
    {
        for (const bool canvas : {false, true})
        {
            for (const bool input : {false, true})
            {
                int expected = no_legend;
                if (!title)
                {
                    expected |= no_title;
                }
                if (canvas)
                {
                    expected |= canvas_only;
                }
                if (!input)
                {
                    expected |= no_inputs;
                }
                EXPECT_EQ(combine_flags({{true, no_legend},
                                         {!title, no_title},
                                         {canvas, canvas_only},
                                         {!input, no_inputs}}),
                          expected);
            }
        }
    }
}
} // namespace
