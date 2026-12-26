/* Independent checks of Jacobi coordinates and the Kepler drift used by WHFast. */
#include "math/jacobi.h"
#include "math/kepler.h"

#include <gtest/gtest.h>
#include <array>
#include <limits>
#include <numbers>

namespace
{
    using namespace astro;
    using math::orbit::jacobi_transform;
    using math::orbit::propagate_kepler;

    template<typename real>
    void expect_vector(vec3<real> actual, vec3<real> expected)
    {
        constexpr real tolerance = 128 * std::numeric_limits<real>::epsilon();
        const auto& [ax, ay, az] = actual;
        const auto& [ex, ey, ez] = expected;
        EXPECT_NEAR(ax, ex, tolerance);
        EXPECT_NEAR(ay, ey, tolerance);
        EXPECT_NEAR(az, ez, tolerance);
    }
    template<typename real>
    class OrbitalDriftTest : public ::testing::Test
    {
        protected:
            vec3_soa<real> positions()
            {
                vec3_soa<real> q;
                q.push_back({1, 2, 3});
                q.push_back({5, 6, 7});
                q.push_back({8, 1, 0});
                q.push_back({6, 7, 8});
                return q;
            }

            void expect_jacobi(const vec3_soa<real>& q, const jacobi_transform<real>& transform)
            {
                expect_vector(q.at(0), {5, 2, 2});
                expect_vector(q.at(1), {4, 4, 4});
                expect_vector(q.at(2), {6, -2, -4});
                expect_vector(q.at(3), {1, 5, 6});
                EXPECT_EQ(transform.gravitational_parameter(1), 8);
                EXPECT_EQ(transform.gravitational_parameter(2), 16);
                EXPECT_EQ(transform.gravitational_parameter(3), 16);
            }

            void expect_round_trip(vec3_soa<real>& q, const vec3_soa<real>& original, const jacobi_transform<real>& transform)
            {
                transform.to_inertial(q);
                for (std::size_t i = 0; i < q.size(); ++i)
                    expect_vector(q.at(i), original.at(i));
            }

            void reject_invalid_inputs()
            {
                std::array<real, 2> masses{0, 1};
                EXPECT_THROW(jacobi_transform<real>(masses, 1), std::invalid_argument);
                masses = {1, -1};
                EXPECT_THROW(jacobi_transform<real>(masses, 1), std::invalid_argument);
                masses = {1, 0};
                EXPECT_THROW(jacobi_transform<real>(masses, 0), std::invalid_argument);
            }

            void initialize_binary(vec3_soa<real>& r, vec3_soa<real>& v)
            {
                r.push_back({-0.5, 0, 0});
                r.push_back({1.5, 0, 0});
                v.push_back({0, -0.5, 1});
                v.push_back({0, 1.5, 1});
            }

            void drift_binary(vec3_soa<real>& r, vec3_soa<real>& v, const jacobi_transform<real>& transform, real dt)
            {
                transform.to_jacobi(r);
                transform.to_jacobi(v);
                const auto [q, w] = propagate_kepler(r.at(1), v.at(1), transform.gravitational_parameter(1), dt);
                r.z[0] += dt * v.z[0];
                r.set(1, q);
                v.set(1, w);
                transform.to_inertial(r);
                transform.to_inertial(v);
            }

            void expect_binary(const vec3_soa<real>& r, const vec3_soa<real>& v, real dt)
            {
                expect_vector(r.at(0), {0, -0.5, dt});
                expect_vector(r.at(1), {0, 1.5, dt});
                expect_vector(v.at(0), {0.5, 0, 1});
                expect_vector(v.at(1), {-1.5, 0, 1});
            }
    };
    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(OrbitalDriftTest, Scalars);

    TYPED_TEST(OrbitalDriftTest, InteriorBarycentersAndTracer)
    {
        const std::array<TypeParam, 4> masses{3, 1, 4, 0};
        const jacobi_transform<TypeParam> transform(masses, 2);
        auto q = this->positions();
        const auto original = q;
        transform.to_jacobi(q);
        this->expect_jacobi(q, transform);
        this->expect_round_trip(q, original, transform);
    }

    TYPED_TEST(OrbitalDriftTest, RejectsInvalidMassesAndSizes)
    {
        this->reject_invalid_inputs();
        const std::array<TypeParam, 2> masses{1, 0};
        const jacobi_transform<TypeParam> transform(masses, 1);
        vec3_soa<TypeParam> q;
        q.resize(1);
        EXPECT_THROW(transform.to_jacobi(q), std::invalid_argument);
        EXPECT_THROW((void)transform.gravitational_parameter(0), std::out_of_range);
    }

    TYPED_TEST(OrbitalDriftTest, CircularBinaryWithMovingBarycenter)
    {
        const std::array<TypeParam, 2> masses{3, 1};
        const jacobi_transform<TypeParam> transform(masses, 2);
        vec3_soa<TypeParam> r, v;
        this->initialize_binary(r, v);
        const TypeParam dt = std::numbers::pi_v<TypeParam> / 2;
        this->drift_binary(r, v, transform, dt);
        this->expect_binary(r, v, dt);
    }

    TYPED_TEST(OrbitalDriftTest, EccentricOrbitFromPeriapsisToApoapsis)
    {
        const auto [r, v] = propagate_kepler<TypeParam>({1, 0, 0}, {0, 0, 3}, 6,
            std::numbers::pi_v<TypeParam> * std::sqrt(TypeParam{8} / 6));
        expect_vector(r, {-3, 0, 0});
        expect_vector(v, {0, 0, -1});
    }

    TYPED_TEST(OrbitalDriftTest, ParabolicPassage)
    {
        const auto [r, v] = propagate_kepler<TypeParam>({1, 0, 0}, {0, 2, 0}, 2, TypeParam{4} / 3);
        expect_vector(r, {0, 2, 0});
        expect_vector(v, {-1, 1, 0});
    }

    TYPED_TEST(OrbitalDriftTest, HyperbolicDriftIsReversible)
    {
        const vec3<TypeParam> r{1, 0, 0}, v{0.25, 2, 0};
        const auto [q, w] = propagate_kepler<TypeParam>(r, v, 1, 1);
        const auto [back_r, back_v] = propagate_kepler<TypeParam>(q, w, 1, -1);
        expect_vector(back_r, r);
        expect_vector(back_v, v);
    }

    TYPED_TEST(OrbitalDriftTest, ZeroDurationAndInvalidInputs)
    {
        const vec3<TypeParam> r{1, 0, 0}, v{0, 1, 0}, zero{};
        const auto [same_r, same_v] = propagate_kepler<TypeParam>(r, v, 1, 0);
        expect_vector(same_r, r);
        expect_vector(same_v, v);
        EXPECT_THROW((void)propagate_kepler<TypeParam>(zero, v, 1, 1), std::invalid_argument);
        EXPECT_THROW((void)propagate_kepler<TypeParam>(r, v, 0, 1), std::invalid_argument);
        EXPECT_THROW((void)propagate_kepler<TypeParam>(r, v, 1, std::numeric_limits<TypeParam>::infinity()),
                     std::invalid_argument);
    }
}
