#include "math/vec3_soa.h"

#include <gtest/gtest.h>
#include <limits>

namespace
{
    using namespace astro;
    TEST(Vec3SoATest, ViewBorrowsTheRequestedRange)
    {
        vec3_soa<double> field{{1, 2}, {3, 4}, {5, 6}};
        const auto view = field.view(1, 1);
        EXPECT_EQ(view.x.data(), field.x.data() + 1);
        field.set(1, {7, 8, 9});
        EXPECT_EQ(view.at(0).y, 8);
        EXPECT_THROW((void)view.at(1), std::out_of_range);
        EXPECT_TRUE(field.view(2, 0).z.empty());
    }

    TEST(Vec3SoATest, RejectsOverflowAndMismatchedAxes)
    {
        vec3_soa<float> field{{1}, {2}, {3}};
        const auto limit = std::numeric_limits<std::size_t>::max();
        EXPECT_THROW((void)field.view(1, limit), std::out_of_range);
        EXPECT_THROW((void)field.view(limit, 1), std::out_of_range);
        vec3_soa<float> invalid{{1}, {}, {3}};
        EXPECT_THROW((void)invalid.view(0, 1), std::out_of_range);
        EXPECT_THROW(field.append(invalid), std::invalid_argument);
        EXPECT_EQ(field.size(), 1u);
    }

    TEST(Vec3SoATest, AppendsAllAxesIncludingSelf)
    {
        vec3_soa<double> field{{1}, {2}, {3}};
        field.append({{4}, {5}, {6}});
        field.append(field);
        ASSERT_EQ(field.size(), 4u);
        EXPECT_EQ(field.at(1).x, 4);
        EXPECT_EQ(field.at(2).y, 2);
        EXPECT_EQ(field.at(3).z, 6);
    }
}
