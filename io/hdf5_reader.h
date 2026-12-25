#pragma once

#include "hdf5_reader.tpp"
#include <filesystem>

namespace io {
    /** Read on one I/O thread. Frames and paths own their storage. */
    template<math::Real real = double>
    class HDF5Reader {
        using Id = particle::ParticleId;
        using History = nbody::Trajectory<real>;
        using Axes = detail::Axes;
        HighFive::File file_;
        std::vector<Id> ids_ = detail::read_ids(file_);
        std::vector<std::size_t> slots_ = nbody::detail::build_slot_index(ids_);
        detail::Datasets datasets_;
        std::size_t frames_{};
        std::optional<nbody::RunMetadata<real>> metadata_;

        void check_range(std::size_t offset, std::size_t count) const {
            if (offset > frames_ || count > frames_ - offset)
                throw std::out_of_range("Frame range exceeds recording");
        }

        auto slot(Id id) const { return nbody::detail::particle_slot(ids_, slots_, id); }

        Vec3<real> point(const Axes& axes, std::size_t index, Id id) const {
            check_range(index, 1);
            const auto column = slot(id);
            Vec3<real> value;
            real* buffers[] = {&value.x, &value.y, &value.z};
            for (std::size_t i = 0; i < axes.size(); ++i)
                axes[i].select({index, column}, {1, 1}).read_raw(buffers[i]);
            return value;
        }

        /** A complete row range fits the shared chunk budget. */
        auto batch(std::size_t offset, std::size_t rows) const {
            nbody::detail::Chunk<real> chunk;
            chunk.times = datasets_.times.select({offset}, {rows}).read<std::vector<real>>();
            chunk.positions =
                detail::coordinates<real>(datasets_.positions, offset, rows, particle_count());
            if (datasets_.velocities)
                chunk.velocities = detail::coordinates<real>(*datasets_.velocities, offset, rows,
                                                             particle_count());
            return chunk;
        }

    public:
        struct Frame {
            real time;
            Vec3SoA<real> positions;
            std::optional<Vec3SoA<real>> velocities;
        };
        struct Path {
            std::vector<real> times;
            Vec3SoA<real> positions;
        };

        explicit HDF5Reader(const std::filesystem::path& path)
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
            metadata_ = detail::read_metadata<real>(file_, ids_, frames_, has_velocities());
        }

        [[nodiscard]] std::size_t frame_count() const noexcept { return frames_; }
        [[nodiscard]] std::size_t particle_count() const noexcept { return ids_.size(); }
        [[nodiscard]] bool has_velocities() const noexcept {
            return datasets_.velocities.has_value();
        }
        [[nodiscard]] std::span<const Id> ids() const noexcept { return ids_; }
        [[nodiscard]] const auto& metadata() const noexcept { return metadata_; }

        /** Only full reads inherit run statistics. */
        [[nodiscard]] History read() const {
            auto history = read(0, frames_);
            if (metadata_)
                history.set_metadata(*metadata_);
            return history;
        }

        [[nodiscard]] History read(std::size_t offset, std::size_t count) const {
            check_range(offset, count);
            History history(ids_, has_velocities());
            auto capacity = nbody::detail::Chunk<real>::capacity(ids_.size(), has_velocities());
            while (count) {
                const auto rows = std::min(count, capacity);
                nbody::detail::TrajectoryAccess::append(history, batch(offset, rows));
                offset += rows;
                count -= rows;
            }
            return history;
        }

        [[nodiscard]] Frame frame(std::size_t index) const {
            check_range(index, 1);
            Frame result{};
            datasets_.times.select({index}, {1}).read_raw(&result.time);
            nbody::detail::check_times<real>({&result.time, 1});
            result.positions =
                detail::coordinates<real>(datasets_.positions, index, 1, ids_.size());
            if (datasets_.velocities)
                result.velocities =
                    detail::coordinates<real>(*datasets_.velocities, index, 1, ids_.size());
            return result;
        }

        [[nodiscard]] Vec3<real> position(std::size_t index, Id id) const {
            return point(datasets_.positions, index, id);
        }
        [[nodiscard]] Vec3<real> velocity(std::size_t index, Id id) const {
            if (!datasets_.velocities)
                throw std::logic_error("Trajectory velocities were not recorded");
            return point(*datasets_.velocities, index, id);
        }

        [[nodiscard]] Path path(Id id) const { return path(id, 0, frames_); }
        [[nodiscard]] Path path(Id id, std::size_t offset, std::size_t count) const {
            check_range(offset, count);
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
