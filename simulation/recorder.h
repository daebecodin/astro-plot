#pragma once

#include "math/astro_time.h"
#include "diagnostics.h"
#include "metadata.h"
#include "time_sampler.h"
#include "system/system.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace astro::nbody
{
    using sample_time = astro::time_input;

    /** An empty selection records every particle in system order. */
    struct record_options
    {
        std::size_t save_every = 1;
        std::optional<sample_time> save_interval{};
        std::vector<sample_time> save_times{};
        std::vector<particle::particle_id> particles{};
        bool velocities = false;
        bool initial = true;
        bool final = true;
        unit_labels units{};
        std::size_t diagnostics_every = 0;
        diagnostic_options diagnostics{};

        [[nodiscard]] constexpr std::size_t diagnostic_interval() const noexcept
        {
            return diagnostics_every ? diagnostics_every : diagnostics.save_every;
        }

        [[nodiscard]] constexpr diagnostic_options resolved_diagnostics() const noexcept
        {
            auto resolved = diagnostics;
            resolved.save_every = diagnostic_interval();
            return resolved;
        }

        bool operator==(const record_options&) const = default;
    };

    /** A destination consumes each borrowed sample before append returns. */
    template<typename Storage, typename real>
    concept recording_storage = math::floating_point<real> &&
        requires(Storage& storage, real time, const ode::state<real>& state)
        {
            { storage.append(time, state) } -> std::same_as<void>;
        };

    /** Track accepted steps independently of the solver and output destination. */
    template<math::floating_point real = double>
    class recorder
    {
        public:
            explicit recorder(record_options options = {});

            /** Supply a nonempty, strictly increasing list of absolute simulation times. */
            recorder(record_options options, std::vector<real> save_times);
            [[nodiscard]] const std::vector<real>& save_times() const noexcept;

            [[nodiscard]] std::optional<real> save_interval() const noexcept
            {
                if (sampler_ && options_.save_interval)
                    return sampler_->interval();
                return {};
            }

            /** Resolve particle IDs once. Reset before switching systems or starting over. */
            void initialize(const system<real>& system);
            void reset() noexcept;

            [[nodiscard]] const record_options& options() const noexcept { return options_; }
            [[nodiscard]] std::size_t sample_count() const noexcept { return samples_; }
            [[nodiscard]] std::span<const particle::particle_id> ids() const noexcept;

            [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }

            /** Simulation supplies solver statistics around each recorded segment. */
            void begin_run(const std::shared_ptr<const system<real>>& system, const auto& solver,
                           std::uint64_t run_id = 0);
            void end_run(const auto& solver, recording_storage<real> auto& storage,
                         bool interrupted = false);

            void initial(real time, const ode::state<real>& state,
                         recording_storage<real> auto& storage);
            void sample(real time, const ode::state<real>& state,
                        recording_storage<real> auto& storage);
            /** Capture solver diagnostics independently of the frame schedule. */
            void sample(const auto& solver, recording_storage<real> auto& storage);
            void final(real time, const ode::state<real>& state,
                       recording_storage<real> auto& storage);

        private:
            record_options options_;
            std::vector<particle::particle_id> all_ids_;
            std::vector<std::size_t> slots_;
            ode::state<real> selected_;
            std::size_t source_size_{};
            std::size_t steps_{};
            std::size_t samples_{};
            std::optional<run_metadata<real>> metadata_;
            std::weak_ptr<const system<real>> source_;
            std::uint64_t run_id_{};  /**< Zero for standalone recorder calls. */
            run_counts baseline_;
            std::optional<real> last_time_;
            std::optional<real> observed_time_;
            std::optional<detail::time_sampler<real>> sampler_;

            void start_session(const std::shared_ptr<const system<real>>& system,
                               const auto& solver);
            [[nodiscard]] run_counts current_counts(const auto& solver) const;
            void resolve_particles(const particle::particle_batch<real>& particles);
            void check_source(const particle::particle_batch<real>& particles) const;
            void check_state(real time, const ode::state<real>& state) const;
            const ode::state<real>& selection(const ode::state<real>& state);
            void publish(real time, const ode::state<real>& state,
                         recording_storage<real> auto& storage);
    };
}

#include "recorder.tpp"
