#pragma once

#include "trajectory.h"
#include "record_validation.h"

#include <algorithm>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace astro::nbody
{
    namespace detail
    {
        /** Sort slot numbers so frame data stays in the caller's particle order. */
        inline std::vector<std::size_t> build_slot_index(std::span<const particle::particle_id> ids)
        {
            std::vector<std::size_t> slots(ids.size());
            std::iota(slots.begin(), slots.end(), std::size_t{0});
            const auto id = [ids](std::size_t slot) { return ids[slot]; };
            std::ranges::sort(slots, {}, id);
            const bool duplicate = std::ranges::adjacent_find(slots, {}, id) != slots.end();
            if (duplicate)
                throw std::invalid_argument("Duplicate trajectory particle ID");
            return slots;
        }

        inline std::size_t particle_slot(std::span<const particle::particle_id> ids,
                                         std::span<const std::size_t> slots,
                                         particle::particle_id id)
        {
            const auto it = std::ranges::lower_bound(slots, id, {},
                [ids](std::size_t slot) { return ids[slot]; });
            const bool found = it != slots.end() && ids[*it] == id;
            if (!found)
                throw std::out_of_range("Particle not recorded in trajectory");
            return *it;
        }
    }

    template<math::floating_point real>
    trajectory<real>::trajectory(std::span<const particle::particle_id> ids, bool record_velocities)
        : ids_(ids.begin(), ids.end()), slots_by_id_(detail::build_slot_index(ids)),
          record_velocities_(record_velocities)
    {
        if (ids_.empty())
            throw std::invalid_argument("Empty trajectory selection");
        frames_per_chunk_ = chunk_type::capacity(particle_count(), record_velocities_);
    }

    /** A copied partial chunk may need its spare capacity restored before appending. */
    template<math::floating_point real>
    auto trajectory<real>::writable_chunk() -> chunk_type&
    {
        const bool start_chunk = frame_count_ % frames_per_chunk_ == 0;
        if (start_chunk)
        {
            chunk_type next;
            next.reserve(frames_per_chunk_, particle_count(), record_velocities_);
            chunks_.push_back(std::move(next));
        }
        else if (chunks_.back().times.capacity() < frames_per_chunk_)
            chunks_.back().reserve(frames_per_chunk_, particle_count(), record_velocities_);
        return chunks_.back();
    }

    template<math::floating_point real>
    void trajectory<real>::check_sample(real time, const ode::state<real>& state) const
    {
        const bool compatible = state.valid_size() && state.size() == particle_count();
        if (!compatible)
            throw std::invalid_argument("Trajectory state dimensions do not match the selection");

        const auto* previous = frame_count_ ? &chunks_.back().times.back() : nullptr;
        detail::check_times<real>({&time, 1}, previous);
    }

    template<math::floating_point real>
    void trajectory<real>::append(real time, const ode::state<real>& state)
    {
        check_sample(time, state);
        writable_chunk().append(time, state, record_velocities_);
        ++frame_count_;
    }

    template<math::floating_point real>
    void trajectory<real>::append(detail::chunk_type<real>&& chunk)
    {
        const auto count = chunk.times.size();
        const bool aligned = frame_count_ % frames_per_chunk_ == 0;
        if (!aligned || !count || count > frames_per_chunk_)
            throw std::invalid_argument("Invalid trajectory chunk boundary");

        const auto entries = count * particle_count();
        const auto valid = [](const auto& field, std::size_t size)
        {
            return field.equal_dimensions() && field.size() == size;
        };
        if (!valid(chunk.positions, entries) ||
            !valid(chunk.velocities, record_velocities_ ? entries : 0))
            throw std::invalid_argument("Invalid trajectory chunk dimensions");

        const auto* previous = frame_count_ ? &chunks_.back().times.back() : nullptr;
        detail::check_times<real>(chunk.times, previous);
        chunks_.push_back(std::move(chunk));
        frame_count_ += count;
    }

    template<math::floating_point real>
    auto trajectory<real>::frame(std::size_t index) const -> frame_type
    {
        if (index >= frame_count_)
            throw std::out_of_range("Unknown trajectory frame");

        const auto& [times, pos, vel] = chunks_[index / frames_per_chunk_];
        const auto local = index % frames_per_chunk_;
        const auto offset = local * particle_count();
        frame_type result{times[local], pos.view(offset, particle_count()), {}};
        if (record_velocities_)
            result.velocities = vel.view(offset, particle_count());
        return result;
    }

    template<math::floating_point real>
    std::size_t trajectory<real>::slot_for(particle::particle_id id) const
    {
        return detail::particle_slot(ids_, slots_by_id_, id);
    }

    template<math::floating_point real>
    vec3<real> trajectory<real>::position(std::size_t index, particle::particle_id id) const
    {
        const auto slot = slot_for(id);
        return frame(index).positions.at(slot);
    }

    template<math::floating_point real>
    vec3<real> trajectory<real>::velocity(std::size_t index, particle::particle_id id) const
    {
        if (!record_velocities_)
            throw std::logic_error("Trajectory velocities were not recorded");
        const auto slot = slot_for(id);
        return frame(index).velocities->at(slot);
    }

    /** Resolve the ID once and visit the same slot across all chunks. */
    template<math::floating_point real>
    auto trajectory<real>::path(particle::particle_id id) const &
    {
        const auto slot = slot_for(id);
        return std::views::iota(std::size_t{0}, frame_count_)
             | std::views::transform([this, slot](std::size_t index)
               {
                   return frame(index).positions.at(slot);
               });
    }
}
