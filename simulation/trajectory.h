#pragma once

#include "chunk.h"
#include "metadata.h"
#include "ode/core/ode_state.h"
#include "particle/particle_id.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace nbody
{
    /** Own sampled states in frame-major order. All frames share one particle order. */
    template<math::Real real = double>
    class Trajectory
    {
        public:
            using Coordinates = Vec3SoAView<real>;

            /** Borrow one frame without copying its coordinate arrays. */
            struct Frame
            {
                real time;
                Coordinates positions;
                std::optional<Coordinates> velocities;
            };

            explicit Trajectory(std::span<const particle::ParticleId> ids,
                                bool record_velocities = false);

            [[nodiscard]] std::size_t frame_count() const noexcept { return frame_count_; }
            [[nodiscard]] std::size_t particle_count() const noexcept { return ids_.size(); }
            [[nodiscard]] bool has_velocities() const noexcept { return record_velocities_; }
            [[nodiscard]] std::span<const particle::ParticleId> ids() const noexcept
            {
                return ids_;
            }

            /** Manually appended trajectories may have no solver metadata. */
            [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }
            void set_metadata(const RunMetadata<real>& run) { metadata_ = run; }

            /** Supply the recorded particles in ids() order at strictly increasing times. */
            void append(real time, const ode::State<real>& state);

            [[nodiscard]] Frame frame(std::size_t index) const;
            [[nodiscard]] Vec3<real> position(std::size_t index, particle::ParticleId id) const;
            [[nodiscard]] Vec3<real> velocity(std::size_t index, particle::ParticleId id) const;

            /** Lazy position samples up to the current frame count. Keep the trajectory alive. */
            [[nodiscard]] auto path(particle::ParticleId id) const &;
            auto path(particle::ParticleId) const && = delete;

        private:
            using Chunk = detail::Chunk<real>;

            static constexpr std::size_t chunk_bytes_ = 8 * 1024 * 1024;
            static constexpr std::size_t max_frames_ = 4096;

            std::optional<RunMetadata<real>> metadata_;
            std::vector<Chunk> chunks_;
            std::vector<particle::ParticleId> ids_;
            std::vector<std::size_t> slots_by_id_;
            std::size_t frame_count_{};
            std::size_t frames_per_chunk_{};
            bool record_velocities_;

            [[nodiscard]] std::size_t chunk_capacity() const noexcept;
            [[nodiscard]] std::size_t slot_for(particle::ParticleId id) const;
            void check_sample(real time, const ode::State<real>& state) const;
            [[nodiscard]] Chunk& writable_chunk();
    };
}

#include "trajectory.tpp"
