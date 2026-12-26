#pragma once

#include "hdf5_writer.h"

namespace astro::io {
    template<math::floating_point real>
    void hdf5_writer<real>::initialize(std::span<const id_type> ids, bool velocities) {
        auto& out = active();
        if (particle_count())
            throw std::logic_error("Writer already initialized");
        if (ids.empty())
            throw std::invalid_argument("Empty particle selection");
        nbody::detail::build_slot_index(ids);
        ids_.assign(ids.begin(), ids.end());
        velocities_ = velocities;
        out.capacity = chunk_type::capacity(ids.size(), velocities);
        commit([&] { create_datasets(out); });
        out.dirty = true;
    }

    template<math::floating_point real> void hdf5_writer<real>::create_datasets(output_state& out) {
        out.file.createAttribute(schema::version_key, schema::version);
        std::vector<std::uint64_t> values;
        values.reserve(particle_count());
        std::ranges::transform(ids(), std::back_inserter(values), &id_type::value);
        out.file.createGroup(schema::particles);
        out.file.createDataSet(schema::ids, values);
        const auto compression = out.options.compression;
        out.datasets.times = detail::create_series<real>(out.file, schema::time, {out.capacity},
                                                         compression);
        auto axis = [&](const std::string& name) {
            return detail::create_series<real>(out.file, name, {out.capacity, particle_count()},
                                               compression);
        };
        out.datasets.positions = detail::axes(schema::positions, axis);
        if (has_velocities())
            out.datasets.velocities = detail::axes(schema::velocities, axis);
    }

    template<math::floating_point real>
    void hdf5_writer<real>::append(real time, const ode::state<real>& state) {
        auto& out = active();
        if (!particle_count())
            throw std::logic_error("Initialize the writer before appending");
        if (!state.valid_size() || state.size() != particle_count())
            throw std::invalid_argument("State dimensions differ from selection");
        nbody::detail::check_times<real>({&time, 1}, frame_count() ? &out.last : nullptr);
        if (!out.chunk.times.capacity())
            out.chunk.reserve(out.capacity, particle_count(), has_velocities());
        out.chunk.append(time, state, has_velocities());
        ++frames_;
        out.dirty = true;
        out.last = time;
        if (out.chunk.times.size() == out.capacity)
            drain(out);
    }

    template<math::floating_point real> void hdf5_writer<real>::drain(output_state& out) {
        if (!out.chunk.times.empty()) {
            write_batch(out.chunk);
            out.chunk.clear();
        }
    }

    template<math::floating_point real>
    void hdf5_writer<real>::prepare_diagnostics(output_state& out,
                                                const nbody::diagnostic_options& options) {
        if (out.diagnostics) {
            if (detail::diagnostic_settings(*out.diagnostics) != options)
                throw std::invalid_argument("Diagnostic settings changed");
            return;
        }
        if (out.run)
            throw std::invalid_argument("Diagnostics disabled for this recording");
        nbody::detail::check_diagnostic_options(options);
        create_diagnostics(out, options);
    }

    template<math::floating_point real>
    void hdf5_writer<real>::create_diagnostics(output_state& out,
                                               const nbody::diagnostic_options& options) {
        commit([&] {
            out.diagnostics = detail::create_diagnostics<real>(out.file, options,
                                                               out.options.compression);
        });
    }

    template<math::floating_point real>
    void hdf5_writer<real>::append_diagnostic(real time, real dt, nbody::run_counts counts,
                                              const nbody::diagnostic_options& options) {
        auto& out = active();
        if (!particle_count())
            throw std::logic_error("Initialize the writer before appending");
        if (out.diagnostics || out.run)
            prepare_diagnostics(out, options);
        if (out.pending.times.empty() && out.last_diagnostic) {
            nbody::detail::check_times<real>({&time, 1}, &*out.last_diagnostic);
            nbody::detail::check_diagnostic_counts(counts, out.last_counts, options);
        }
        if (!out.pending.times.capacity())
            out.pending.reserve(detail::diagnostic_capacity, options);
        out.pending.append(time, dt, counts, options);
        if (!out.diagnostics)
            create_diagnostics(out, options);
        out.dirty = true;
        if (out.pending.times.size() == detail::diagnostic_capacity)
            drain_diagnostics(out);
    }

    template<math::floating_point real>
    void hdf5_writer<real>::write_batch(const nbody::diagnostic_history<real>& samples) {
        auto& out = active();
        commit([&] {
            detail::write_diagnostics(*out.diagnostics, out.diagnostics_written, samples);
        });
        out.diagnostics_written += samples.times.size();
        out.last_diagnostic = samples.times.back();
        out.last_counts = samples.last_counts();
    }

    template<math::floating_point real>
    void hdf5_writer<real>::drain_diagnostics(output_state& out) {
        if (out.pending.times.empty())
            return;
        write_batch(out.pending);
        out.pending.clear();
    }

    /** Write coordinates first. Never retry partial HDF5 writes. */
    template<math::floating_point real>
    void hdf5_writer<real>::write_batch(const chunk_type& chunk) {
        auto& out = active();
        commit([&] {
            const auto& [times, positions, velocities] = chunk;
            const auto rows = times.size();
            const auto start = frame_count() - rows;
            auto write = [&](detail::axis_datasets& axes, const auto& data) {
                const auto& [x, y, z] = data;
                const real* buffers[] = {x.data(), y.data(), z.data()};
                for (std::size_t i = 0; i < axes.size(); ++i) {
                    axes[i].resize({frame_count(), particle_count()});
                    axes[i].select({start, 0}, {rows, particle_count()}).write_raw(buffers[i]);
                }
            };
            write(out.datasets.positions, positions);
            if (has_velocities())
                write(*out.datasets.velocities, velocities);
            out.datasets.times.resize({frame_count()});
            out.datasets.times.select({start}, {rows}).write_raw(times.data());
        });
    }

    template<math::floating_point real>
    void hdf5_writer<real>::write(const nbody::trajectory<real>& history) {
        const auto& samples = history.diagnostics();
        const auto options = history.diagnostic_settings();
        nbody::detail::check_diagnostic_columns(samples, options);
        nbody::detail::check_diagnostic_history<real>(samples);
        if (history.metadata()) {
            nbody::detail::check_run(*history.metadata(), history.frame_count(), history.has_velocities());
            nbody::detail::check_diagnostic_count(*history.metadata(), samples.times.size());
        }
        initialize(history.ids(), history.has_velocities());
        if (options.save_every || !samples.times.empty())
            prepare_diagnostics(*output_, options);
        if (!samples.times.empty())
            write_batch(samples);
        for (const auto& chunk : nbody::detail::trajectory_access::chunks(history)) {
            frames_ += chunk.times.size();
            output_->last = chunk.times.back();
            write_batch(chunk);
        }
        if (history.metadata())
            set_metadata(*history.metadata());
        else if (output_->options.flush_on_record)
            flush();
    }

    template<math::floating_point real> void hdf5_writer<real>::set_metadata(const run_type& run) {
        auto& out = active();
        nbody::detail::check_run(run, frame_count(), has_velocities());
        nbody::detail::check_diagnostic_count(run, out.diagnostic_count());
        if (out.run && out.run->settings != run.settings)
            throw std::invalid_argument("Recording settings changed");
        if (!out.run) {
            nbody::detail::check_settings(*run.settings);
            const auto id = &nbody::recorded_particle<real>::id;
            if (ids().empty() || !std::ranges::equal(run.settings->particles, ids(), {}, id))
                throw std::invalid_argument("Mismatched particle order");
        }

        /* Preserve enabled columns even before the first diagnostic sample. */
        if (run.settings->diagnostics.save_every || out.diagnostics)
            prepare_diagnostics(out, run.settings->diagnostics);

        /* Only the latest cumulative counters are needed at the next checkpoint. */
        out.run = run;
        out.dirty = true;
        if (out.options.flush_on_record)
            flush();
    }

    template<math::floating_point real>
    void hdf5_writer<real>::flush() {
        auto& out = active();
        if (!out.dirty)
            return;
        if (out.run) {
            nbody::detail::check_run(*out.run, frames_, velocities_);
            nbody::detail::check_diagnostic_count(*out.run, out.diagnostic_count());
        }

        drain(out);
        drain_diagnostics(out);
        commit([&] {
            if (out.run) {
                if (!out.statistics) {
                    detail::write_settings(out.file, *out.run->settings);
                    out.statistics = out.file.createGroup(schema::statistics);
                }
                detail::statistics(detail::write_fields{*out.statistics}, *out.run);
            }
            out.file.flush();
        });
        out.dirty = false;
    }
}
