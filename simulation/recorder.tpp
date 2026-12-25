#pragma once

#include "recorder.h"
#include "math/numerical.h"
#include "record_validation.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace nbody
{
    namespace detail
    {
        /** Validate a sorted copy so the requested output order stays intact. */
        inline void check_record_options(const RecordOptions& options)
        {
            check_cadence(options.save_every, options.save_interval, false);

            auto sorted = options.particles;
            std::ranges::sort(sorted);
            const bool duplicate = std::ranges::adjacent_find(sorted) != sorted.end();
            if (duplicate)
                throw std::invalid_argument("Duplicate recording particle ID");
        }

        template<math::Real real>
        real record_interval(const RecordOptions& options)
        {
            const double value = *options.save_interval;
            if (value > std::numeric_limits<real>::max())
                throw std::invalid_argument("Invalid recording time interval");
            if (math::numeric::zero(static_cast<real>(value)))
                throw std::invalid_argument("Recording interval below solver precision");
            return static_cast<real>(value);
        }

        /** Plain append-only destinations can handle their own schema. */
        void check_destination(const auto& storage, std::span<const particle::ParticleId> ids,
                               bool velocities)
        {
            if constexpr (requires { { storage.is_open() } -> std::convertible_to<bool>; })
                if (!storage.is_open())
                    throw std::logic_error("Recording storage is unavailable");
            if constexpr (requires { storage.ids(); })
                if (!std::ranges::equal(storage.ids(), ids))
                    throw std::invalid_argument("Recording particle order differs from storage");
            if constexpr (requires { storage.has_velocities(); })
                if (storage.has_velocities() != velocities)
                    throw std::invalid_argument("Recording velocity setting differs from storage");
        }
    }

    template<math::Real real>
    Recorder<real>::Recorder(RecordOptions options) : options_(std::move(options))
    {
        detail::check_record_options(options_);
        if (options_.save_interval)
            sampler_.emplace(detail::record_interval<real>(options_));
    }

    template<math::Real real>
    Recorder<real>::Recorder(RecordOptions options, std::vector<real> save_times)
        : Recorder(std::move(options))
    {
        detail::check_cadence(options_.save_every, options_.save_interval, true);
        sampler_.emplace(std::move(save_times));
    }

    template<math::Real real>
    const std::vector<real>& Recorder<real>::save_times() const noexcept
    {
        static const std::vector<real> empty;
        return sampler_ ? sampler_->times() : empty;
    }

    template<math::Real real>
    std::span<const particle::ParticleId> Recorder<real>::ids() const noexcept
    {
        return options_.particles.empty() ? all_ids_ : options_.particles;
    }

    template<math::Real real>
    void Recorder<real>::reset() noexcept
    {
        source_size_ = steps_ = samples_ = 0;
        metadata_.reset();
        source_.reset();
        run_id_ = 0;
        last_time_.reset();
        observed_time_.reset();
        if (sampler_)
            sampler_->reset();
        all_ids_.clear();
        slots_.clear();
    }

    template<math::Real real>
    void Recorder<real>::begin_run(const std::shared_ptr<const System<real>>& system,
                                    const auto& solver, std::uint64_t run_id)
    {
        if (metadata_ && run_id_ != run_id)
            throw std::invalid_argument("Reset recorder before changing simulation runs");
        const bool changed = metadata_ && (source_.lock() != system ||
                                          metadata_->settings->method != solver.get_method());
        if (!system || changed)
            throw std::invalid_argument("Reset recorder before changing system or solver");
        baseline_ = detail::solver_counts(solver);
        if (!metadata_)
        {
            start_session(system, solver);
            run_id_ = run_id;
        }
    }

    template<math::Real real>
    void Recorder<real>::start_session(const std::shared_ptr<const System<real>>& system,
                                        const auto& solver)
    {
        initialize(*system);
        auto settings = std::make_shared<const RunSettings<real>>(
            detail::run_settings(*system, solver, *this));
        metadata_.emplace(RunMetadata<real>{
            .settings = settings, .start_time = solver.get_t(), .end_time = solver.get_t()});
        source_ = system;
    }

    /** Count only work done during recording, excluding ordinary solve calls between segments. */
    template<math::Real real>
    void Recorder<real>::update_counts(const auto& solver)
    {
        auto& run = metadata_.value();
        const auto now = detail::solver_counts(solver);
        run.counts.accepted += now.accepted - baseline_.accepted;
        run.counts.rejected += now.rejected - baseline_.rejected;
        run.counts.evaluations += now.evaluations - baseline_.evaluations;
        run.end_time = solver.get_t();
        run.samples = samples_;
    }

    template<math::Real real>
    void Recorder<real>::end_run(const auto& solver, RecordingStorage<real> auto& storage)
    {
        update_counts(solver);
        if constexpr (requires { storage.set_metadata(*metadata_); })
            storage.set_metadata(*metadata_);
    }

    /** Reuse the selected-state buffers and resolve each requested ID once per session. */
    template<math::Real real>
    void Recorder<real>::initialize(const System<real>& system)
    {
        const auto& particles = system.particles();
        if (math::numeric::nonzero(source_size_))
            return check_source(particles);

        const auto source = particles.ids();
        if (options_.particles.empty())
            all_ids_.assign(source.begin(), source.end());
        else
            resolve_particles(particles);
        source_size_ = source.size();
    }

    template<math::Real real>
    void Recorder<real>::resolve_particles(const particle::ParticleBatch<real>& particles)
    {
        slots_.clear();
        slots_.reserve(options_.particles.size());
        for (const auto id : options_.particles)
            slots_.push_back(particles.slot_for(id));
        selected_.resize(slots_.size());
    }

    /** Reject a changed particle layout before reusing cached slots. */
    template<math::Real real>
    void Recorder<real>::check_source(const particle::ParticleBatch<real>& particles) const
    {
        const auto source = particles.ids();
        const auto selected = ids();
        if (source.size() != source_size_)
            throw std::invalid_argument("Reset recorder after changing systems");
        for (std::size_t i = 0; i < selected.size(); ++i)
            if (source[slots_.empty() ? i : slots_[i]] != selected[i])
                throw std::invalid_argument("Recorded particle order changed");
    }

    template<math::Real real>
    void Recorder<real>::check_state(real time, const ode::State<real>& state) const
    {
        if (math::numeric::zero(source_size_))
            throw std::logic_error("Initialize recorder before sampling");
        const bool compatible = state.valid_size() && state.size() == source_size_;
        if (!compatible)
            throw std::invalid_argument("Recording state does not match system");
        const bool rewind = observed_time_ && time < *observed_time_;
        if (!math::numeric::finite(time) || rewind)
            throw std::invalid_argument("Invalid recording time or missing recorder reset");
    }

    template<math::Real real>
    const ode::State<real>& Recorder<real>::selection(const ode::State<real>& state)
    {
        if (slots_.empty())
            return state;
        const auto& [pos, vel] = state;
        for (std::size_t i = 0; i < slots_.size(); ++i)
        {
            selected_.pos.set(i, pos.at(slots_[i]));
            if (options_.velocities || sampler_)
                selected_.vel.set(i, vel.at(slots_[i]));
        }
        return selected_;
    }

    /** Skip a shared boundary and publish counters only after the destination succeeds. */
    template<math::Real real>
    void Recorder<real>::publish(real time, const ode::State<real>& state,
                               RecordingStorage<real> auto& storage)
    {
        if (last_time_ && math::numeric::equal_to(time, *last_time_))
            return;
        storage.append(time, state);
        last_time_ = time;
        ++samples_;
    }

    template<math::Real real>
    void Recorder<real>::initial(real time, const ode::State<real>& state,
                                 RecordingStorage<real> auto& storage)
    {
        check_state(time, state);
        /* Set up storage before the first sample, even when the initial frame is disabled. */
        if constexpr (requires { storage.initialize(ids(), options_.velocities); })
            if (!observed_time_)
                storage.initialize(ids(), options_.velocities);
        detail::check_destination(storage, ids(), options_.velocities);
        const auto& source = selection(state);
        const bool scheduled = sampler_ && sampler_->begin(time, source);
        const bool first = options_.initial && !observed_time_;
        if (scheduled || first)
            publish(time, source, storage);
        observed_time_ = time;
    }

    /** Only accepted steps advance the cadence. Boundary samples leave it unchanged. */
    template<math::Real real>
    void Recorder<real>::sample(real time, const ode::State<real>& state,
                                RecordingStorage<real> auto& storage)
    {
        check_state(time, state);
        ++steps_;
        auto emit = [&](real t, const auto& data) { publish(t, data, storage); };
        if (sampler_)
            sampler_->sample(time, selection(state), emit);
        else if (math::numeric::zero(steps_ % options_.save_every))
            publish(time, selection(state), storage);
        observed_time_ = time;
    }

    template<math::Real real>
    void Recorder<real>::final(real time, const ode::State<real>& state,
                               RecordingStorage<real> auto& storage)
    {
        check_state(time, state);
        if (options_.final)
            publish(time, selection(state), storage);
        observed_time_ = time;
    }
}
