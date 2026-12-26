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
        auto create = [&](const std::string& name, std::vector<std::size_t> shape) {
            HighFive::DataSetCreateProps props;
            props.add(HighFive::Chunking(std::vector<hsize_t>(shape.begin(), shape.end())));
            if (out.options.compression)
                props.add(HighFive::Deflate(out.options.compression));
            auto maximum = shape;
            maximum.front() = HighFive::DataSpace::UNLIMITED;
            shape.front() = 0;
            return out.file.template createDataSet<real>(name, HighFive::DataSpace(shape, maximum),
                                                         props);
        };
        out.datasets.times = create(schema::time, {out.capacity});
        auto axis = [&](const std::string& name) {
            return create(name, {out.capacity, particle_count()});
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
        initialize(history.ids(), history.has_velocities());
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
        if (out.run && out.run->settings != run.settings)
            throw std::invalid_argument("Recording settings changed");
        if (!out.run) {
            nbody::detail::check_settings(*run.settings);
            const auto id = &nbody::recorded_particle<real>::id;
            if (ids().empty() || !std::ranges::equal(run.settings->particles, ids(), {}, id))
                throw std::invalid_argument("Mismatched particle order");
        }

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
        if (out.run)
            nbody::detail::check_run(*out.run, frames_, velocities_);

        drain(out);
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
