#pragma once

#include "hdf5_reader.tpp"
#include <filesystem>

namespace astro::io {
    /** Read on one I/O thread. Frames and paths own their storage. */
    template<math::floating_point real = double>
    class hdf5_reader {
        using id_type = particle::particle_id;
        using history_type = nbody::trajectory<real>;
        using axis_datasets = detail::axis_datasets;
        HighFive::File file_;
        std::vector<id_type> ids_ = detail::read_ids(file_);
        std::vector<std::size_t> slots_ = nbody::detail::build_slot_index(ids_);
        detail::datasets_type datasets_;
        std::size_t frames_{};
        std::optional<detail::diagnostic_datasets> diagnostics_;
        std::size_t diagnostic_count_{};
        std::optional<nbody::run_metadata<real>> metadata_;

        static void check_range(std::size_t offset, std::size_t count, std::size_t size) {
            if (offset > size || count > size - offset)
                throw std::out_of_range("Requested range exceeds recording");
        }

        auto slot(id_type id) const { return nbody::detail::particle_slot(ids_, slots_, id); }

        vec3<real> point(const axis_datasets& axes, std::size_t index, id_type id) const {
            check_range(index, 1, frames_);
            const auto column = slot(id);
            vec3<real> value;
            auto& [x, y, z] = value;
            real* buffers[] = {&x, &y, &z};
            for (std::size_t i = 0; i < axes.size(); ++i)
                axes[i].select({index, column}, {1, 1}).read_raw(buffers[i]);
            return value;
        }

        /** A complete row range fits the shared chunk budget. */
        auto batch(std::size_t offset, std::size_t rows) const {
            nbody::detail::chunk_type<real> chunk;
            chunk.times = datasets_.times.select({offset}, {rows}).read<std::vector<real>>();
            chunk.positions =
                detail::coordinates<real>(datasets_.positions, offset, rows, particle_count());
            if (datasets_.velocities)
                chunk.velocities = detail::coordinates<real>(*datasets_.velocities, offset, rows,
                                                             particle_count());
            return chunk;
        }

    public:
        struct frame_type {
            real time;
            vec3_soa<real> positions;
            std::optional<vec3_soa<real>> velocities;
        };
        struct path_type {
            std::vector<real> times;
            vec3_soa<real> positions;
        };

        explicit hdf5_reader(const std::filesystem::path& path)
            : file_(path.string(), HighFive::File::ReadOnly) {
            datasets_.times = file_.getDataSet(schema::time);
            frames_ = detail::vector_length(datasets_.times);
            const auto type = datasets_.times.getDataType();
            if (type.getClass() != HighFive::DataTypeClass::Float || type.getSize() > sizeof(real))
                throw std::invalid_argument("Incompatible trajectory precision");
            const std::vector shape{frames_, ids_.size()};
            auto open = [&](const std::string& name) {
                auto data = file_.getDataSet(name);
                if (data.getDimensions() != shape || data.getDataType() != type)
                    throw std::invalid_argument("Inconsistent trajectory axis dimensions or type");
                return data;
            };
            datasets_.positions = detail::axes(schema::positions, open);
            if (file_.exist(schema::velocity))
                datasets_.velocities = detail::axes(schema::velocities, open);
            diagnostics_ = detail::open_diagnostics(file_, type);
            if (diagnostics_)
                diagnostic_count_ = detail::vector_length(diagnostics_->times);
            metadata_ = detail::read_metadata<real>(file_, ids_, frames_, has_velocities(),
                                                     diagnostic_settings());
            if (metadata_)
                nbody::detail::check_diagnostic_count(*metadata_, diagnostic_count_);
        }

        [[nodiscard]] std::size_t frame_count() const noexcept { return frames_; }
        [[nodiscard]] std::size_t particle_count() const noexcept { return ids_.size(); }
        [[nodiscard]] bool has_velocities() const noexcept {
            return datasets_.velocities.has_value();
        }
        [[nodiscard]] std::span<const id_type> ids() const noexcept { return ids_; }
        [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }

        [[nodiscard]] bool has_diagnostics() const noexcept { return diagnostics_.has_value(); }
        [[nodiscard]] std::size_t diagnostic_count() const noexcept { return diagnostic_count_; }
        [[nodiscard]] nbody::diagnostic_options diagnostic_settings() const noexcept {
            if (diagnostics_)
                return detail::diagnostic_settings(*diagnostics_);
            return {};
        }

        [[nodiscard]] nbody::diagnostic_history<real> diagnostics() const {
            return diagnostics(0, diagnostic_count_);
        }

        /* Diagnostic indices count accepted-step samples independently of frames. */
        [[nodiscard]] nbody::diagnostic_history<real> diagnostics(std::size_t offset,
                                                                   std::size_t count) const {
            check_range(offset, count, diagnostic_count_);
            if (!count)
                return {};
            return detail::read_diagnostics<real>(*diagnostics_, offset, count);
        }

        /** Only full reads inherit run statistics and diagnostic samples. */
        [[nodiscard]] history_type read() const {
            auto history = read(0, frames_);
            if (metadata_)
                history.set_metadata(*metadata_);
            if (diagnostics_)
                nbody::detail::trajectory_access::set_diagnostics(
                    history, diagnostics(), diagnostic_settings());
            return history;
        }

        [[nodiscard]] history_type read(std::size_t offset, std::size_t count) const {
            check_range(offset, count, frames_);
            history_type history(ids_, has_velocities());
            auto capacity =
                nbody::detail::chunk_type<real>::capacity(ids_.size(), has_velocities());
            while (count) {
                const auto rows = std::min(count, capacity);
                nbody::detail::trajectory_access::append(history, batch(offset, rows));
                offset += rows;
                count -= rows;
            }
            return history;
        }

        [[nodiscard]] frame_type frame(std::size_t index) const {
            check_range(index, 1, frames_);
            frame_type result{};
            datasets_.times.select({index}, {1}).read_raw(&result.time);
            nbody::detail::check_times<real>({&result.time, 1});
            result.positions =
                detail::coordinates<real>(datasets_.positions, index, 1, ids_.size());
            if (datasets_.velocities)
                result.velocities =
                    detail::coordinates<real>(*datasets_.velocities, index, 1, ids_.size());
            return result;
        }

        [[nodiscard]] vec3<real> position(std::size_t index, id_type id) const {
            return point(datasets_.positions, index, id);
        }
        [[nodiscard]] vec3<real> velocity(std::size_t index, id_type id) const {
            if (!datasets_.velocities)
                throw std::logic_error("Trajectory velocities were not recorded");
            return point(*datasets_.velocities, index, id);
        }

        [[nodiscard]] path_type path(id_type id) const { return path(id, 0, frames_); }
        [[nodiscard]] path_type path(id_type id, std::size_t offset, std::size_t count) const {
            check_range(offset, count, frames_);
            const auto column = slot(id);
            if (!count)
                return {};
            auto times = datasets_.times.select({offset}, {count}).read<std::vector<real>>();
            nbody::detail::check_times<real>(times);
            return {std::move(times),
                    detail::coordinates<real>(datasets_.positions, offset, count, 1, column)};
        }
    };
}
