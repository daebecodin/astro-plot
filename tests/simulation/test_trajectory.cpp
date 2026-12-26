#include "simulation/trajectory.h"

#include <gtest/gtest.h>
#include <array>
#include <limits>
#include <utility>

namespace
{
    using namespace astro;
    using Id = particle::particle_id;

    template<math::floating_point real>
    class TrajectoryTest : public ::testing::Test
    {
        protected:
            std::array<Id, 2> ids{Id{19}, Id{3}};
            ode::state<real> state;

            void SetUp() override
            {
                state.resize(2);
                state.pos.set(0, {1, 2, 3});
                state.pos.set(1, {4, 5, 6});
                state.vel.set(1, {7, 8, 9});
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(TrajectoryTest, Scalars);

    TYPED_TEST(TrajectoryTest, DiagnosticSettingsDefaultWhenRunSettingsAreMissing)
    {
        nbody::trajectory<TypeParam> history(this->ids);
        EXPECT_EQ(history.diagnostic_settings(), nbody::diagnostic_options{});
        history.set_metadata({});
        EXPECT_EQ(history.diagnostic_settings(), nbody::diagnostic_options{});
    }

    TYPED_TEST(TrajectoryTest, ManualDiagnosticsValidateBeforeChangingHistory)
    {
        nbody::trajectory<TypeParam> history(this->ids);
        const nbody::diagnostic_options options{.save_every = 2};
        const nbody::run_counts counts{.rejected = 2, .evaluations = 9};
        EXPECT_THROW(history.append_diagnostic(1, 0, counts, options), std::invalid_argument);
        EXPECT_EQ(history.diagnostic_settings().save_every, 0u);
        history.append_diagnostic(1, 0.5, counts, options);
        EXPECT_EQ(history.diagnostic_settings(), options);
        EXPECT_THROW(history.append_diagnostic(2, 0.5, counts, {.save_every = 3}),
                     std::invalid_argument);
        EXPECT_THROW(history.append_diagnostic(2, 0.5, {.rejected = 1, .evaluations = 9}, options),
                     std::invalid_argument);
        EXPECT_THROW(history.append_diagnostic(2, 0.5, {.rejected = 2, .evaluations = 8}, options),
                     std::invalid_argument);
        EXPECT_THROW(history.append_diagnostic(std::numeric_limits<TypeParam>::infinity(),
                                               0.5, counts, options), std::invalid_argument);
        history.append_diagnostic(2, 0.5, counts, options);
        EXPECT_EQ(history.diagnostics().times.size(), 2u);
    }

    TYPED_TEST(TrajectoryTest, DiagnosticBufferReusesOnlySelectedColumns)
    {
        nbody::diagnostic_history<TypeParam> data;
        const nbody::diagnostic_options options{.save_every = 1, .evaluations = false};
        data.reserve(32, options);
        data.append(1, 1, {}, options);
        data.clear();
        const auto& [times, timesteps, evaluations, rejections] = data;
        EXPECT_TRUE(times.empty() && timesteps.empty() && evaluations.empty() && rejections.empty());
        EXPECT_GE(times.capacity(), 32u);
        EXPECT_GE(timesteps.capacity(), 32u);
        EXPECT_EQ(evaluations.capacity(), 0u);
        EXPECT_GE(rejections.capacity(), 32u);
    }

    TYPED_TEST(TrajectoryTest, OwnsSamplesAndPreservesParticleOrder)
    {
        nbody::trajectory<TypeParam> history(this->ids);
        EXPECT_EQ(history.frame_count(), 0u);
        EXPECT_EQ(history.particle_count(), 2u);
        EXPECT_FALSE(history.has_velocities());
        history.append(-1, this->state);
        this->ids[0] = Id{5};
        this->state.pos.x[0] = 99;
        EXPECT_EQ(history.ids()[0], Id{19});
        EXPECT_EQ(history.position(0, Id{19}).x, 1);
        EXPECT_EQ(history.position(0, Id{3}).z, 6);
        EXPECT_EQ(history.frame(0).time, -1);
        EXPECT_FALSE(history.frame(0).velocities);
        EXPECT_THROW((void)history.velocity(0, Id{3}), std::logic_error);
        EXPECT_THROW((void)history.position(0, Id{5}), std::out_of_range);
        EXPECT_THROW((void)history.frame(1), std::out_of_range);
    }

    TYPED_TEST(TrajectoryTest, TransferredChunksPreserveFrameAlignment)
    {
        nbody::trajectory<TypeParam> history(this->ids);
        using Access = nbody::detail::trajectory_access;
        nbody::detail::chunk_type<TypeParam> chunk;
        chunk.times = {1};
        EXPECT_THROW(Access::append(history, std::move(chunk)), std::invalid_argument);
        chunk.positions = this->state.pos;
        const auto* coordinates = chunk.positions.x.data();
        Access::append(history, std::move(chunk));
        EXPECT_EQ(history.frame(0).positions.x.data(), coordinates);

        nbody::detail::chunk_type<TypeParam> next;
        next.times = {2};
        next.positions = this->state.pos;
        EXPECT_THROW(Access::append(history, std::move(next)), std::invalid_argument);
        history.append(2, this->state);
        EXPECT_EQ(history.frame_count(), 2u);
    }

    TYPED_TEST(TrajectoryTest, FramesAndPathsCrossChunkBoundaries)
    {
        nbody::trajectory<TypeParam> history(this->ids, true);
        history.append(0, this->state);
        const auto first = history.frame(0);
        for (std::size_t i = 1; i <= 8192; ++i)
        {
            this->state.pos.y[1] = static_cast<TypeParam>(5 + i);
            this->state.vel.z[1] = static_cast<TypeParam>(9 + i);
            history.append(static_cast<TypeParam>(i), this->state);
        }
        EXPECT_EQ(history.frame_count(), 8193u);
        EXPECT_EQ(first.positions.y.data(), history.frame(0).positions.y.data());
        EXPECT_EQ(first.positions.y[1], 5);
        ASSERT_TRUE(first.velocities);
        EXPECT_EQ(first.velocities->z[1], 9);
        EXPECT_EQ(history.velocity(4096, Id{3}).z, 4105);
        EXPECT_EQ(history.frame(8192).time, 8192);
        const auto path = history.path(Id{3});
        EXPECT_EQ(path.size(), history.frame_count());
        std::size_t index = 0;
        for (const auto point : path)
        {
            EXPECT_EQ(point.y, 5 + index);
            ++index;
        }
    }

    TYPED_TEST(TrajectoryTest, CopiedPartialChunkGrowsIndependently)
    {
        nbody::trajectory<TypeParam> original(this->ids, true);
        original.append(0, this->state);
        auto copy = original;
        this->state.vel.x[1] = 42;
        copy.append(1, this->state);
        EXPECT_EQ(original.frame_count(), 1u);
        EXPECT_EQ(copy.frame(0).velocities->at(1).x, 7);
        EXPECT_EQ(copy.frame(1).velocities->at(1).x, 42);
    }

    TYPED_TEST(TrajectoryTest, RejectsInvalidSelectionsAndSamples)
    {
        using History = nbody::trajectory<TypeParam>;
        EXPECT_THROW((void)History(std::span<const Id>{}), std::invalid_argument);
        const std::array duplicates{Id{3}, Id{19}, Id{3}};
        EXPECT_THROW((void)History(duplicates), std::invalid_argument);
        History history(this->ids, true);
        history.append(1, this->state);
        EXPECT_THROW(history.append(1, this->state), std::invalid_argument);
        EXPECT_THROW(history.append(0, this->state), std::invalid_argument);
        EXPECT_THROW(history.append(std::numeric_limits<TypeParam>::infinity(), this->state),
                     std::invalid_argument);
        this->state.vel.z.clear();
        EXPECT_THROW(history.append(2, this->state), std::invalid_argument);
        this->state.resize(3);
        EXPECT_THROW(history.append(2, this->state), std::invalid_argument);
        EXPECT_EQ(history.frame_count(), 1u);
        this->state.resize(2);
        history.append(2, this->state);
        EXPECT_EQ(history.frame_count(), 2u);
    }
}
