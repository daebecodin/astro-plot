#pragma once

#include "metadata.h"
#include "time_sampler.h"
#include "system/system.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace nbody
{
    /** An empty selection records every particle in system order. */
    struct RecordOptions
    {
        std::size_t save_every = 1;
        std::optional<double> save_interval{};
        std::vector<particle::ParticleId> particles{};
        bool velocities = false;
        bool initial = true;
        bool final = true;
        UnitLabels units{};

        bool operator==(const RecordOptions&) const = default;
    };

    /** A destination consumes each borrowed sample before append returns. */
    template<typename Storage, typename real>
    concept RecordingStorage = math::Real<real> &&
        requires(Storage& storage, real time, const ode::State<real>& state)
        {
            { storage.append(time, state) } -> std::same_as<void>;
        };

    /** Track accepted steps independently of the solver and output destination. */
    template<math::Real real = double>
    class Recorder
    {
        public:
            explicit Recorder(RecordOptions options = {});

            /** Supply a nonempty, strictly increasing list of absolute simulation times. */
            Recorder(RecordOptions options, std::vector<real> save_times);
            [[nodiscard]] const std::vector<real>& save_times() const noexcept;

            /** Resolve particle IDs once. Reset before switching systems or starting over. */
            void initialize(const System<real>& system);
            void reset() noexcept;

            [[nodiscard]] const RecordOptions& options() const noexcept { return options_; }
            [[nodiscard]] std::size_t sample_count() const noexcept { return samples_; }
            [[nodiscard]] std::span<const particle::ParticleId> ids() const noexcept;

            [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }

            /** Simulation supplies solver statistics around each recorded segment. */
            void begin_run(const std::shared_ptr<const System<real>>& system, const auto& solver,
                           std::uint64_t run_id = 0);
            void end_run(const auto& solver, RecordingStorage<real> auto& storage);

            void initial(real time, const ode::State<real>& state,
                         RecordingStorage<real> auto& storage);
            void sample(real time, const ode::State<real>& state,
                        RecordingStorage<real> auto& storage);
            void final(real time, const ode::State<real>& state,
                       RecordingStorage<real> auto& storage);

        private:
            RecordOptions options_;
            std::vector<particle::ParticleId> all_ids_;
            std::vector<std::size_t> slots_;
            ode::State<real> selected_;
            std::size_t source_size_{};
            std::size_t steps_{};
            std::size_t samples_{};
            std::optional<RunMetadata<real>> metadata_;
            std::weak_ptr<const System<real>> source_;
            std::uint64_t run_id_{};  /**< Zero for standalone recorder calls. */
            RunCounts baseline_;
            std::optional<real> last_time_;
            std::optional<real> observed_time_;
            std::optional<detail::TimeSampler<real>> sampler_;

            void start_session(const std::shared_ptr<const System<real>>& system,
                               const auto& solver);
            void update_counts(const auto& solver);
            void resolve_particles(const particle::ParticleBatch<real>& particles);
            void check_source(const particle::ParticleBatch<real>& particles) const;
            void check_state(real time, const ode::State<real>& state) const;
            const ode::State<real>& selection(const ode::State<real>& state);
            void publish(real time, const ode::State<real>& state,
                         RecordingStorage<real> auto& storage);
    };
}

#include "recorder.tpp"
