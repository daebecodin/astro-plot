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

namespace astro::nbody
{
    /** Rebuild from each stage's positions while retaining the three work buffers. */
    template<math::floating_point real = double>
    class barnes_hut
    {
        using calc = math::grav::constant_type<real>;
        using cube = math::octree::cube<calc>;
        using monopole = math::barnes_hut::monopole<calc>;
        using point_type = vec3<calc>;
        using indices_view = std::span<std::size_t>;
        using octants = std::array<std::size_t, 8>;

        static constexpr std::size_t leaf_capacity = 8;
        static constexpr std::size_t max_depth = 64;

        /** Index zero is the root and can never be a child. Only leaves have a count. */
        struct node_type
        {
            cube bounds;
            monopole source;
            octants children{};
            std::size_t begin{}, count{};
        };

        /** Borrow inputs only for the duration of a single force evaluation. */
        struct stage_view
        {
            const vec3_soa<real>& positions;
            std::span<const real> masses;
            calc G, eps2, theta;

            point_type point(std::size_t i) const
            {
                const auto& [x, y, z] = positions;
                return {x[i], y[i], z[i]};
            }

            monopole source(std::size_t i) const { return {masses[i], point(i)}; }

            void add(point_type& result, point_type target, monopole source) const;
        };

        std::vector<node_type> nodes_;
        std::vector<std::size_t> indices_, scratch_;

        cube root_cube(const stage_view& stage) const;
        octants partition(const stage_view& stage, indices_view sources, point_type center);
        std::size_t build(const stage_view& stage, cube bounds, indices_view sources,
                          std::size_t depth);
        void walk(const stage_view& stage, const node_type& node, std::size_t target,
                  bool inside, point_type& result) const;

        public:
            /** Supply separate, equally sized fields. θ = 0 opens every internal node. */
            void operator()(const vec3_soa<real>& positions, std::span<const real> masses,
                            vec3_soa<real>& acceleration, calc G, real softening,
                            real opening_angle = real{0.5});
    };

    /** For repeated evaluations, keep a BarnesHut instance to reuse its allocations. */
    template<math::floating_point real>
    void barnes_hut_acceleration(const vec3_soa<real>& positions,
                                 std::span<const std::type_identity_t<real>> masses,
                                 vec3_soa<real>& acceleration, math::grav::constant_type<real> G,
                                 std::type_identity_t<real> softening,
                                 std::type_identity_t<real> opening_angle = real{0.5})
    {
        barnes_hut<real>{}(positions, masses, acceleration, G, softening, opening_angle);
    }
}

#include "barnes_hut.tpp"
