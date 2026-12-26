#include "system/barnes_hut.h"
#include "system/direct_gravity.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <random>

namespace
{
    using namespace astro;
    TEST(Octree, ChildCentersMatchOctantsAndFacesAreInclusive)
    {
        using namespace math::octree;
        constexpr cube<double> root{{2, -3, 5}, 4};
        static_assert(contains(root, {6, -7, 9}));
        static_assert(!contains(root, {7, -3, 5}));
        static_assert(!contains(root, {2, -8, 5}));
        static_assert(!contains(root, {2, -3, 10}));
        static_assert(octant(root.center, root.center) == 0b111);
        for (std::size_t i = 0; i < 8; ++i)
        {
            const auto [center, half_width] = child(root, i);
            EXPECT_EQ(half_width, 2);
            EXPECT_EQ(octant(center, root.center), i);
            EXPECT_TRUE(contains(root, center));
        }
        EXPECT_THROW((void)child(root, 8), std::out_of_range);
    }

    template<typename real>
    class BarnesHutTest : public ::testing::Test
    {
        protected:
            nbody::barnes_hut<real> tree;
            vec3_soa<real> pos, acc, exact;
            std::vector<real> masses;

            void populate(std::size_t n)
            {
                pos.resize(n);
                acc.resize(n);
                exact.resize(n);
                masses.resize(n);
                std::mt19937 random(37);
                std::uniform_real_distribution<real> sample(-1, 1);
                for (std::size_t i = 0; i < n; ++i)
                {
                    pos.set(i, {sample(random), sample(random), sample(random)});
                    masses[i] = i % 7 ? real{2} + sample(random) : real{};
                }
            }

            double relative_error(real angle)
            {
                const real eps = real{0.125};
                tree(pos, masses, acc, 1, eps, angle);
                nbody::direct_acceleration(pos, std::span<const real>(masses), exact, 1, eps);
                double error{}, norm{};
                for (std::size_t i = 0; i < masses.size(); ++i)
                {
                    const auto diff = math::vec::distance(acc.at(i), exact.at(i));
                    error += diff * diff;
                    norm += math::vec::squared_magnitude(exact.at(i));
                }
                return std::sqrt(error / norm);
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(BarnesHutTest, Scalars);

    TYPED_TEST(BarnesHutTest, RebuildsAtNewPositionsAndSizes)
    {
        const double tolerance = 32 * std::numeric_limits<TypeParam>::epsilon();
        this->populate(513);
        EXPECT_LT(this->relative_error(0), tolerance);
        EXPECT_LT(this->relative_error(0.5), 0.02);
        this->pos.set(1, {27, -14, 8});
        this->masses[2] = 0;
        EXPECT_LT(this->relative_error(0), tolerance);
        this->populate(12);
        EXPECT_LT(this->relative_error(0), tolerance);
    }

    TYPED_TEST(BarnesHutTest, DistantTracerSeesMonopoleAndNeverContributesMass)
    {
        using real = TypeParam;
        this->populate(10);
        for (int i = 0; i < 10; ++i)
        {
            this->pos.set(i, {static_cast<real>(i - 4), 0, 0});
            this->masses[i] = 1;
        }
        this->pos.x[9] = 32;
        this->masses[9] = 0;
        nbody::barnes_hut_acceleration(this->pos, this->masses, this->acc, 1, 0);
        EXPECT_EQ(this->acc.x[9], -9.0 / 1024);
        EXPECT_NEAR(this->acc.x[4], 0, 1e-14);
        this->tree(this->pos, this->masses, this->acc, 1, 0, 0);
        EXPECT_LT(this->acc.x[9], -9.0 / 1024);
    }

    TYPED_TEST(BarnesHutTest, HandlesCoincidentSourcesAndEmptyTrees)
    {
        this->populate(24);
        std::ranges::fill(this->masses, 1);
        for (std::size_t i = 0; i < this->pos.size(); ++i)
            this->pos.set(i, {});
        EXPECT_THROW(this->tree(this->pos, this->masses, this->acc, 1, 0), std::domain_error);
        this->tree(this->pos, this->masses, this->acc, 1, 1);
        EXPECT_EQ(this->acc.x[0], 0);
        std::ranges::fill(this->masses, 0);
        this->acc.set(0, {1, 2, 3});
        this->tree(this->pos, this->masses, this->acc, 1, 0);
        EXPECT_EQ(this->acc.z[0], 0);
        this->populate(0);
        this->tree(this->pos, this->masses, this->acc, 1, 0);
    }

    TYPED_TEST(BarnesHutTest, CoincidentClusterWithOutlierTerminatesAtDepthLimit)
    {
        this->populate(20);
        std::ranges::fill(this->masses, 1);
        for (std::size_t i = 0; i < this->pos.size(); ++i)
            this->pos.set(i, {});
        this->pos.x.back() = 1;
        EXPECT_LT(this->relative_error(0), 32 * std::numeric_limits<TypeParam>::epsilon());
        EXPECT_THROW(this->tree(this->pos, this->masses, this->acc, 1, 0), std::domain_error);
    }

    TYPED_TEST(BarnesHutTest, SingleSourceExcludesSelfAndAcceleratesTracers)
    {
        this->populate(3);
        this->masses = {0, 2, 0};
        this->pos.set(0, {-1, 0, 0});
        this->pos.set(1, {0, 0, 0});
        this->pos.set(2, {2, 0, 0});
        this->tree(this->pos, this->masses, this->acc, 2, 0);
        EXPECT_EQ(this->acc.x[0], 4);
        EXPECT_EQ(this->acc.x[1], 0);
        EXPECT_EQ(this->acc.x[2], -1);
    }

    TYPED_TEST(BarnesHutTest, RejectsInvalidInputsBeforeWriting)
    {
        this->populate(20);
        const auto invalid = std::numeric_limits<TypeParam>::quiet_NaN();
        auto evaluate = [&](TypeParam theta)
        {
            this->tree(this->pos, this->masses, this->acc, 1, 0, theta);
        };
        this->acc.x[0] = 9;
        EXPECT_THROW(evaluate(-1), std::invalid_argument);
        EXPECT_THROW(evaluate(invalid), std::invalid_argument);
        EXPECT_THROW(this->tree(this->pos, this->masses, this->pos, 1, 0), std::invalid_argument);
        this->masses[0] = -1;
        EXPECT_THROW(evaluate(0), std::invalid_argument);
        EXPECT_EQ(this->acc.x[0], 9);
    }
}
