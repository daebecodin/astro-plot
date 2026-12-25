#pragma once

#include "trajectory.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace nbody
{
    namespace detail
    {
        /** Sort slot numbers so frame data stays in the caller's particle order. */
        inline std::vector<std::size_t> build_slot_index(std::span<const particle::ParticleId> ids)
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
    }

    template<math::Real real>
    Trajectory<real>::Trajectory(std::span<const particle::ParticleId> ids, bool record_velocities)
        : ids_(ids.begin(), ids.end()), slots_by_id_(detail::build_slot_index(ids)),
          record_velocities_(record_velocities)
    {
        if (ids_.empty())
            throw std::invalid_argument("Empty trajectory selection");
        frames_per_chunk_ = chunk_capacity();
    }

    /** Count scalar entries, including one timestamp. A large frame gets its own chunk. */
    template<math::Real real>
    std::size_t Trajectory<real>::chunk_capacity() const noexcept
    {
        const std::size_t components = record_velocities_ ? 6 : 3;
        constexpr std::size_t available = chunk_bytes_ / sizeof(real);
        const bool oversized = particle_count() > (available - 1) / components;
        if (oversized)
            return 1;

        const auto frame_size = 1 + particle_count() * components;
        return std::min(available / frame_size, max_frames_);
    }

    /** A copied partial chunk may need its spare capacity restored before appending. */
    template<math::Real real>
    auto Trajectory<real>::writable_chunk() -> Chunk&
    {
        const bool start_chunk = frame_count_ % frames_per_chunk_ == 0;
        if (start_chunk)
        {
            Chunk next;
            next.reserve(frames_per_chunk_, particle_count(), record_velocities_);
            chunks_.push_back(std::move(next));
        }
        else if (chunks_.back().times.capacity() < frames_per_chunk_)
            chunks_.back().reserve(frames_per_chunk_, particle_count(), record_velocities_);
        return chunks_.back();
    }

    template<math::Real real>
    void Trajectory<real>::check_sample(real time, const ode::State<real>& state) const
    {
        const bool compatible = state.valid_size() && state.size() == particle_count();
        if (!compatible)
            throw std::invalid_argument("Trajectory state dimensions do not match the selection");

        const bool advances = frame_count_ == 0 || time > chunks_.back().times.back();
        if (!std::isfinite(time) || !advances)
            throw std::invalid_argument("Trajectory times must be finite and strictly increasing");
    }

    template<math::Real real>
    void Trajectory<real>::append(real time, const ode::State<real>& state)
    {
        check_sample(time, state);
        auto& chunk = writable_chunk();
        chunk.positions.append(state.pos);
        if (record_velocities_)
            chunk.velocities.append(state.vel);
        chunk.times.push_back(time);
        ++frame_count_;
    }

    template<math::Real real>
    auto Trajectory<real>::frame(std::size_t index) const -> Frame
    {
        if (index >= frame_count_)
            throw std::out_of_range("Unknown trajectory frame");

        const auto& [times, pos, vel] = chunks_[index / frames_per_chunk_];
        const auto local = index % frames_per_chunk_;
        const auto offset = local * particle_count();
        Frame result{times[local], pos.view(offset, particle_count()), {}};
        if (record_velocities_)
            result.velocities = vel.view(offset, particle_count());
        return result;
    }

    template<math::Real real>
    std::size_t Trajectory<real>::slot_for(particle::ParticleId id) const
    {
        const auto it = std::ranges::lower_bound(slots_by_id_, id, {},
            [this](std::size_t slot) { return ids_[slot]; });
        const bool found = it != slots_by_id_.end() && ids_[*it] == id;
        if (!found)
            throw std::out_of_range("Particle not recorded in trajectory");
        return *it;
    }

    template<math::Real real>
    Vec3<real> Trajectory<real>::position(std::size_t index, particle::ParticleId id) const
    {
        const auto slot = slot_for(id);
        return frame(index).positions.at(slot);
    }

    template<math::Real real>
    Vec3<real> Trajectory<real>::velocity(std::size_t index, particle::ParticleId id) const
    {
        if (!record_velocities_)
            throw std::logic_error("Trajectory velocities were not recorded");
        const auto slot = slot_for(id);
        return frame(index).velocities->at(slot);
    }

    /** Resolve the ID once and visit the same slot across all chunks. */
    template<math::Real real>
    auto Trajectory<real>::path(particle::ParticleId id) const &
    {
        const auto slot = slot_for(id);
        return std::views::iota(std::size_t{0}, frame_count_)
             | std::views::transform([this, slot](std::size_t index)
               {
                   return frame(index).positions.at(slot);
               });
    }
}
