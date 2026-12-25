/** @file test_particle_batch.cpp
 * @brief Verify ordered storage, validation and ID lifetime for both scalar types.
 */
#include "particle/particle_batch.h"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>

namespace
{
    template<typename real>
    class ParticleBatchTest : public ::testing::Test
    {
        protected:
            particle::ParticleBatch<real> batch;
            const particle::Particle<real> body{"Mars", 1, 2, {3, 4, 5}, {6, 7, 8}};

            void expect_reserved_body(particle::ParticleId id)
            {
                ASSERT_EQ(batch.size(), 1u);
                EXPECT_EQ(batch.slot_for(id), 0u);
                EXPECT_EQ(batch.names().front(), "Mars");
                EXPECT_EQ(batch.initial_state().vel.z.front(), 8);
            }

            void reject(const particle::Particle<real>& candidate)
            {
                EXPECT_FALSE(valid_particle(candidate));
                EXPECT_THROW(batch.add(candidate), std::invalid_argument);
                EXPECT_EQ(batch.size(), 1u);
            }

            void reject_invalid_properties(real invalid)
            {
                auto candidate = body;
                candidate.mass = invalid;
                reject(candidate);
                candidate = body;
                candidate.radius = invalid;
                reject(candidate);
            }

            void reject_invalid_coordinates(real infinity, real nan)
            {
                auto candidate = body;
                candidate.position.z = infinity;
                reject(candidate);
                candidate = body;
                candidate.velocity.y = nan;
                reject(candidate);
            }

            void expect_aligned_fields()
            {
                ASSERT_EQ(batch.size(), 3u);
                ASSERT_EQ(batch.ids().size(), 3u);
                ASSERT_EQ(batch.names().size(), 3u);
                ASSERT_EQ(batch.masses().size(), 3u);
                ASSERT_EQ(batch.radii().size(), 3u);
            }

            void expect_survivors(particle::ParticleId first, particle::ParticleId mars, particle::ParticleId last)
            {
                EXPECT_EQ(batch.ids()[0], first);
                EXPECT_EQ(batch.ids()[1], mars);
                EXPECT_EQ(batch.ids()[2], last);
                EXPECT_EQ(batch.slot_for(mars), 1u);
                EXPECT_EQ(batch.slot_for(last), 2u);
            }

            void expect_mars(particle::ParticleId mars)
            {
                ASSERT_TRUE(valid_size(batch.initial_state()));
                ASSERT_EQ(batch.initial_state().size(), 3u);
                const auto [name, mass, radius, pos, vel] = get_particle(batch, mars);
                EXPECT_EQ(name, "Mars");
                EXPECT_EQ(mass, 1);
                EXPECT_EQ(radius, 2);
                expect_coordinates(pos, vel);
            }

            void expect_coordinates(Vec3<real> pos, Vec3<real> vel)
            {
                EXPECT_EQ(pos.x, 3);
                EXPECT_EQ(pos.y, 4);
                EXPECT_EQ(pos.z, 5);
                EXPECT_EQ(vel.x, 6);
                EXPECT_EQ(vel.y, 7);
                EXPECT_EQ(vel.z, 8);
            }

            void expect_missing_ids(particle::ParticleId removed)
            {
                for (const auto id : {removed, particle::ParticleId{99}})
                {
                    EXPECT_EQ(batch.erase(id), std::nullopt);
                    EXPECT_THROW((void)batch.slot_for(id), std::out_of_range);
                    EXPECT_THROW((void)get_particle(batch, id), std::out_of_range);
                }
            }

            void empty_pair(particle::ParticleId first)
            {
                const auto last = batch.add(body);
                EXPECT_EQ(batch.erase(last), 1u);
                EXPECT_EQ(batch.erase(first), 0u);
                EXPECT_TRUE(is_empty(batch));
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(ParticleBatchTest, Scalars);

    TYPED_TEST(ParticleBatchTest, ReservationPreservesSizeAndContents)
    {
        auto& batch = this->batch;
        batch.reserve(4);
        EXPECT_TRUE(is_empty(batch));
        const auto id = batch.add(this->body);
        batch.reserve(0);
        batch.reserve(8);
        this->expect_reserved_body(id);
    }

    TYPED_TEST(ParticleBatchTest, AcceptsUnnamedZeroMassTracers)
    {
        const particle::Particle<TypeParam> tracer{};
        ASSERT_TRUE(valid_particle(tracer));
        const auto id = this->batch.add(tracer);
        EXPECT_EQ(id.value, 0u);
        const auto copy = get_particle(this->batch, id);
        EXPECT_TRUE(copy.name.empty());
        EXPECT_EQ(copy.mass, 0);
        EXPECT_EQ(copy.radius, 0);
    }

    TYPED_TEST(ParticleBatchTest, InvalidInputsDoNotConsumeIds)
    {
        auto& batch = this->batch;
        batch.add(this->body);
        const auto infinity = std::numeric_limits<TypeParam>::infinity();
        const auto nan = std::numeric_limits<TypeParam>::quiet_NaN();
        for (const auto invalid : {TypeParam{-1}, infinity, nan})
            this->reject_invalid_properties(invalid);
        this->reject_invalid_coordinates(infinity, nan);
        EXPECT_EQ(batch.add(this->body).value, 1u);
    }

    TYPED_TEST(ParticleBatchTest, MiddleErasePreservesOrderAndAllFields)
    {
        const auto first = this->batch.add({"Sun", 12});
        const auto removed = this->batch.add({"Earth", 3});
        const auto mars = this->batch.add(this->body);
        const auto last = this->batch.add({"Tracer", 0});
        ASSERT_EQ(this->batch.erase(removed), 1u);
        ASSERT_NO_FATAL_FAILURE(this->expect_aligned_fields());
        this->expect_survivors(first, mars, last);
        this->expect_mars(mars);
    }

    TYPED_TEST(ParticleBatchTest, UnknownAndErasedIdsCannotAddressSurvivors)
    {
        auto& batch = this->batch;
        const auto removed = batch.add(this->body);
        const auto survivor = batch.add(this->body);
        ASSERT_EQ(batch.erase(removed), 0u);
        this->expect_missing_ids(removed);
        EXPECT_EQ(batch.size(), 1u);
        EXPECT_EQ(batch.slot_for(survivor), 0u);
    }

    TYPED_TEST(ParticleBatchTest, EmptyingAndReservingDoNotRecycleIds)
    {
        auto& batch = this->batch;
        const auto first = batch.add(this->body);
        this->empty_pair(first);
        batch.reserve(2);
        const auto next = batch.add(this->body);
        EXPECT_EQ(next.value, 2u);
        EXPECT_EQ(batch.slot_for(next), 0u);
        EXPECT_FALSE(batch.erase(first));
    }
}
