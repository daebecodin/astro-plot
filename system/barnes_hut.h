#pragma once

#include "math/barnes_hut.h"
#include "math/grav.h"
#include "math/octree.h"
#include "math/vec3_soa.h"

#include <array>
#include <cstddef>
#include <span>
#include <type_traits>
#include <vector>

namespace nbody
{
    /** Rebuild from each stage's positions while retaining the three work buffers. */
    template<math::Real real = double>
    class BarnesHut
    {
        using Calc = math::grav::constant_type<real>;
        using Cube = math::octree::Cube<Calc>;
        using Monopole = math::barnes_hut::Monopole<Calc>;
        using Point = Vec3<Calc>;
        using Indices = std::span<std::size_t>;
        using Octants = std::array<std::size_t, 8>;

        static constexpr std::size_t leaf_capacity = 8;
        static constexpr std::size_t max_depth = 64;

        /** Index zero is the root and can never be a child. Only leaves have a count. */
        struct Node
        {
            Cube bounds;
            Monopole source;
            Octants children{};
            std::size_t begin{}, count{};
        };

        /** Borrow inputs only for the duration of a single force evaluation. */
        struct Stage
        {
            const Vec3SoA<real>& positions;
            std::span<const real> masses;
            Calc G, eps2, theta;

            Point point(std::size_t i) const
            {
                return {positions.x[i], positions.y[i], positions.z[i]};
            }

            void add(Point& result, Point target, Monopole source) const;
        };

        std::vector<Node> nodes_;
        std::vector<std::size_t> indices_, scratch_;

        Cube root_cube(const Stage& stage) const;
        Octants partition(const Stage& stage, Indices sources, Point center);
        std::size_t build(const Stage& stage, Cube bounds, Indices sources, std::size_t depth);
        void walk(const Stage& stage, const Node& node, std::size_t target,
                  bool inside, Point& result) const;

        public:
            /** Supply separate, equally sized fields. θ = 0 opens every internal node. */
            void operator()(const Vec3SoA<real>& positions, std::span<const real> masses,
                            Vec3SoA<real>& acceleration, Calc G, real softening,
                            real opening_angle = real{0.5});
    };

    /** For repeated evaluations, keep a BarnesHut instance to reuse its allocations. */
    template<math::Real real>
    void barnes_hut_acceleration(const Vec3SoA<real>& positions,
                                 std::span<const std::type_identity_t<real>> masses,
                                 Vec3SoA<real>& acceleration, math::grav::constant_type<real> G,
                                 std::type_identity_t<real> softening,
                                 std::type_identity_t<real> opening_angle = real{0.5})
    {
        BarnesHut<real>{}(positions, masses, acceleration, G, softening, opening_angle);
    }
}

#include "barnes_hut.tpp"
