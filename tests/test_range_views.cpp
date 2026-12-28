/** @file
 * Verify the loop views against plain index loops.
 */
#include "detail/range_views.h"

#include <cstddef>
#include <gtest/gtest.h>
#include <limits>
#include <ranges>
#include <vector>

namespace
{
using plots::detail::enumerate;
using plots::detail::strided_indices;

TEST(RangeViews, EnumerateReachesTheOriginalElements)
{
    std::vector<std::size_t> values{5, 6, 7};
    for (const auto &[i, value] : enumerate(values))
    {
        value += i;
    }
    EXPECT_EQ(values, (std::vector<std::size_t>{5, 7, 9}));
}

/** Every start, end and step up to 12, including starts at or beyond the end. */
TEST(RangeViews, StridedIndicesMatchAnIndexLoop)
{
    constexpr std::size_t limit = 12;
    for (std::size_t first = 0; first <= limit; ++first)
    {
        for (std::size_t end = 0; end <= limit; ++end)
        {
            for (std::size_t step = 1; step <= limit; ++step)
            {
                std::vector<std::size_t> expected;
                for (std::size_t i = first; i < end; i += step)
                {
                    expected.push_back(i);
                }
                const auto indices = strided_indices(first, end, step);
                EXPECT_EQ(static_cast<std::size_t>(std::ranges::size(indices)), expected.size());
                EXPECT_EQ(std::ranges::to<std::vector<std::size_t>>(indices), expected)
                    << "first " << first << ", end " << end << ", step " << step;
            }
        }
    }
}

TEST(RangeViews, StridedIndicesAcceptAStepBeyondTheEnd)
{
    constexpr auto step = static_cast<std::size_t>(std::numeric_limits<int>::max());
    EXPECT_EQ(std::ranges::to<std::vector<std::size_t>>(strided_indices(2, 5, step)), std::vector<std::size_t>{2});
}
} // namespace
