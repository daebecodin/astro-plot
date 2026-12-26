#pragma once

#include "barnes_hut.h"
#include "direct_gravity.h"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace astro::nbody
{
    /** Bound massive sources only. A tracer may lie outside the root. */
    template<math::floating_point real>
    auto barnes_hut<real>::root_cube(const stage_view& stage) const -> cube
    {
        cube root{};
        const auto midpoint = [&](const auto& axis)
        {
            const auto coordinate = [&](std::size_t i) { return axis[i]; };
            const auto [lo, hi] = std::ranges::minmax_element(indices_, {}, coordinate);
            const calc lower = axis[*lo], upper = axis[*hi];
            const calc center = std::midpoint(lower, upper);
            root.half_width = std::max({root.half_width, center - lower, upper - center});
            return center;
        };
        const auto& [x, y, z] = stage.positions;
        root.center = {midpoint(x), midpoint(y), midpoint(z)};
        return root;
    }

    /** Counting sort into eight contiguous ranges without moving particle data. */
    template<math::floating_point real>
    auto barnes_hut<real>::partition(const stage_view& stage, indices_view sources,
                                     point_type center) -> octants
    {
        octants counts{}, next{};
        const auto octant = [&](std::size_t i)
        {
            return math::octree::octant(stage.point(i), center);
        };
        for (auto i : sources)
            ++counts[octant(i)];
        std::exclusive_scan(counts.begin(), counts.end(), next.begin(), std::size_t{0});
        for (auto i : sources)
            scratch_[next[octant(i)]++] = i;
        std::copy_n(scratch_.begin(), sources.size(), sources.begin());
        return counts;
    }

    /** Keep the node local while recursive calls can reallocate the node vector. */
    template<math::floating_point real>
    std::size_t barnes_hut<real>::build(const stage_view& stage, cube bounds, indices_view sources,
                                       std::size_t depth)
    {
        const auto index = nodes_.size();
        nodes_.emplace_back();
        node_type node{};
        node.bounds = bounds;
        const bool leaf = sources.size() <= leaf_capacity || depth == max_depth ||
                          numeric::zero(bounds.half_width / 2);
        if (leaf)
        {
            node.begin = static_cast<std::size_t>(sources.data() - indices_.data());
            node.count = sources.size();
            for (auto i : sources)
                node.source = combine(node.source, stage.source(i));
        }
        else
        {
            const auto counts = partition(stage, sources, bounds.center);
            for (std::size_t k = 0; k < counts.size(); ++k)
            {
                if (!counts[k])
                    continue;
                const auto cube = math::octree::child(bounds, k);
                const auto child = build(stage, cube, sources.first(counts[k]), depth + 1);
                node.children[k] = child;
                node.source = combine(node.source, nodes_[child].source);
                sources = sources.subspan(counts[k]);
            }
        }
        nodes_[index] = node;
        return index;
    }

    /** Leaves and accepted cells use the same softened force as direct gravity. */
    template<math::floating_point real>
    void barnes_hut<real>::stage_view::add(point_type& result, point_type target,
                                           monopole source) const
    {
        const auto& [mass, center] = source;
        const auto& [sx, sy, sz] = center;
        const auto& [tx, ty, tz] = target;
        auto& [ax, ay, az] = result;
        const calc dx = sx - tx, dy = sy - ty, dz = sz - tz;
        const calc scale = detail::pair_scale(dx, dy, dz, G, eps2) * mass;
        ax += scale * dx;
        ay += scale * dy;
        az += scale * dz;
    }

    /** Follow the target's octant on split planes so its own mass is never approximated. */
    template<math::floating_point real>
    void barnes_hut<real>::walk(const stage_view& stage, const node_type& node, std::size_t target,
                               bool inside, point_type& result) const
    {
        const auto point = stage.point(target);
        if (node.count)
        {
            for (auto i : std::span(indices_).subspan(node.begin, node.count))
                if (i != target)
                    stage.add(result, point, stage.source(i));
            return;
        }

        const auto distance = math::vec::distance(point, node.source.center);
        if (math::barnes_hut::can_approximate(node.bounds.half_width, distance,
                                              stage.theta, inside))
        {
            stage.add(result, point, node.source);
            return;
        }

        const auto path = math::octree::octant(point, node.bounds.center);
        for (std::size_t k = 0; k < node.children.size(); ++k)
            if (const auto child = node.children[k])
                walk(stage, nodes_[child], target, inside && k == path, result);
    }

    template<math::floating_point real>
    void barnes_hut<real>::operator()(const vec3_soa<real>& positions, std::span<const real> masses,
                                     vec3_soa<real>& acceleration, calc G, real softening,
                                     real opening_angle)
    {
        detail::check_storage(positions, masses, acceleration);
        const auto eps2 = detail::checked_softening_squared(G, softening);
        detail::check_sources(positions, masses);
        if (!numeric::nonnegative_finite(opening_angle))
            throw std::invalid_argument("Opening angle must be finite and nonnegative");

        nodes_.clear();
        indices_.clear();
        indices_.reserve(masses.size());
        for (std::size_t i = 0; i < masses.size(); ++i)
            if (numeric::positive(masses[i]))
                indices_.push_back(i);
        if (indices_.empty())
            return detail::clear_acceleration(acceleration);

        const stage_view stage{positions, masses, G, eps2, opening_angle};
        const auto root = root_cube(stage);
        scratch_.resize(indices_.size());
        build(stage, root, indices_, 0);
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            point_type sum{};
            const bool inside = masses[i] > 0 || math::octree::contains(root, stage.point(i));
            walk(stage, nodes_.front(), i, inside, sum);
            const auto& [ax, ay, az] = sum;
            acceleration.set(i, {static_cast<real>(ax), static_cast<real>(ay),
                                 static_cast<real>(az)});
        }
    }
}
