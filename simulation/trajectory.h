#pragma once

#include "chunk.h"
#include "diagnostics.h"
#include "metadata.h"
#include "ode/core/ode_state.h"
#include "particle/particle_id.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>
#include <utility>

namespace astro::nbody
{
    namespace detail { struct trajectory_access; }

    /** Own sampled states in frame-major order. All frames share one particle order. */
    template<math::floating_point real = double>
    class trajectory
    {
        public:
            using coordinates_type = vec3_soa_view<real>;

            /** Borrow one frame without copying its coordinate arrays. */
            struct frame_type
            {
                real time;
                coordinates_type positions;
                std::optional<coordinates_type> velocities;
            };

            explicit trajectory(std::span<const particle::particle_id> ids,
                                bool record_velocities = false);

            [[nodiscard]] std::size_t frame_count() const noexcept { return frame_count_; }
            [[nodiscard]] std::size_t particle_count() const noexcept { return ids_.size(); }
            [[nodiscard]] bool has_velocities() const noexcept { return record_velocities_; }
            [[nodiscard]] std::span<const particle::particle_id> ids() const noexcept
            {
                return ids_;
            }

            /** Diagnostic times are accepted step endpoints, independent of frame times. */
            [[nodiscard]] const auto& diagnostics() const noexcept { return diagnostics_; }

            /** Manual storage can supply diagnostic settings without solver metadata. */
            [[nodiscard]] diagnostic_options diagnostic_settings() const noexcept
            {
                if (metadata_ && metadata_->settings)
                    return metadata_->settings->diagnostics;
                return manual_diagnostics_;
            }

            void append_diagnostic(real time, real dt, run_counts counts,
                                   const diagnostic_options& options)
            {
                const bool first = diagnostics_.times.empty() && !metadata_;
                if (!first && diagnostic_settings() != options)
                    throw std::invalid_argument("Diagnostic settings changed");
                diagnostics_.append(time, dt, counts, options);
                if (first)
                    manual_diagnostics_ = options;
            }

            /** Manually appended trajectories may have no solver metadata. */
            [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }
            void set_metadata(const run_metadata<real>& run) { metadata_ = run; }

            /** Supply the recorded particles in ids() order at strictly increasing times. */
            void append(real time, const ode::state<real>& state);

            [[nodiscard]] frame_type frame(std::size_t index) const;
            [[nodiscard]] vec3<real> position(std::size_t index, particle::particle_id id) const;
            [[nodiscard]] vec3<real> velocity(std::size_t index, particle::particle_id id) const;

            /** Lazy position samples up to the current frame count. Keep the trajectory alive. */
            [[nodiscard]] auto path(particle::particle_id id) const &;
            auto path(particle::particle_id) const && = delete;

        private:
            friend struct detail::trajectory_access;
            using chunk_type = detail::chunk_type<real>;

            void append(chunk_type&& chunk);

            diagnostic_history<real> diagnostics_;
            diagnostic_options manual_diagnostics_{};
            std::optional<run_metadata<real>> metadata_;
            std::vector<chunk_type> chunks_;
            std::vector<particle::particle_id> ids_;
            std::vector<std::size_t> slots_by_id_;
            std::size_t frame_count_{};
            std::size_t frames_per_chunk_{};
            bool record_velocities_;

            [[nodiscard]] std::size_t slot_for(particle::particle_id id) const;
            void check_sample(real time, const ode::state<real>& state) const;
            [[nodiscard]] chunk_type& writable_chunk();
    };

    /** Internal access for storage and analysis without exposing the trajectory layout. */
    struct detail::trajectory_access
    {
        template<math::floating_point real>
        static std::size_t slot_for(const trajectory<real>& history, particle::particle_id id)
        {
            return history.slot_for(id);
        }

        template<math::floating_point real>
        static std::span<const detail::chunk_type<real>> chunks(const trajectory<real>& history)
        {
            return history.chunks_;
        }

        template<math::floating_point real>
        static void set_diagnostics(trajectory<real>& history, diagnostic_history<real>&& samples,
                                    diagnostic_options options)
        {
            history.diagnostics_ = std::move(samples);
            if (!history.metadata_)
                history.manual_diagnostics_ = options;
        }

        template<math::floating_point real>
        static void append(trajectory<real>& history, chunk_type<real>&& chunk)
        {
            history.append(std::move(chunk));
        }
    };
}

#include "trajectory.tpp"
