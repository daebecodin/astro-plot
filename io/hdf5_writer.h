#pragma once

#include "hdf5_metadata.h"
#include "simulation/trajectory.h"
#include <algorithm>
#include <concepts>
#include <filesystem>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace io {
    struct HDF5Options {
        unsigned compression = 0; /**< Zero disables deflate. Levels 1 through 9 enable it. */
        bool overwrite = false;
        bool flush_on_record = true;

        bool operator==(const HDF5Options&) const = default;
    };

    /** One recording per file. Keep HighFive operations on one I/O thread. */
    template<math::Real real = double>
    class HDF5Writer {
        using Chunk = nbody::detail::Chunk<real>;
        using Id = particle::ParticleId;
        using Run = nbody::RunMetadata<real>;
        using File = HighFive::File;

        /** Closing releases all handles and buffers but preserves the recording summary. */
        struct Output {
            File file;
            HDF5Options options;
            detail::Datasets datasets;
            Chunk chunk;
            std::optional<Run> run;
            std::size_t capacity{};
            real last{};
            std::optional<HighFive::Group> statistics;
            bool dirty{};
        };

        std::unique_ptr<Output> output_;
        std::vector<Id> ids_;
        std::size_t frames_{};
        bool velocities_{};

        Output& active() {
            if (!is_open())
                throw std::logic_error("HDF5 writer is closed or failed");
            return *output_;
        }

        /** A partial write cannot be retried. Release all handles if it throws. */
        void commit(std::invocable auto&& operation) {
            try {
                operation();
            } catch (...) {
                output_.reset();
                throw;
            }
        }

        void take(HDF5Writer& other) noexcept {
            output_ = std::move(other.output_);
            ids_ = std::exchange(other.ids_, {});
            frames_ = std::exchange(other.frames_, 0);
            velocities_ = std::exchange(other.velocities_, false);
        }

        void create_datasets(Output& out);
        void write_batch(const Chunk& chunk);
        void drain(Output& out);

    public:
        explicit HDF5Writer(const std::filesystem::path& path, HDF5Options options = {}) {
            if (options.compression > 9)
                throw std::invalid_argument("Invalid HDF5 compression level");
            auto mode = options.overwrite ? File::Overwrite : File::Excl;
            output_ = std::make_unique<Output>(File(path.string(), mode), options);
        }

        HDF5Writer(HDF5Writer&& other) noexcept { take(other); }

        HDF5Writer& operator=(HDF5Writer&& other) {
            if (this != &other) {
                close();
                take(other);
            }
            return *this;
        }

        ~HDF5Writer() noexcept {
            try { close(); }
            catch (...) { /* Explicit close reports delayed errors. */ }
        }

        void initialize(std::span<const Id> ids, bool velocities);
        void append(real time, const ode::State<real>& state);
        void write(const nbody::Trajectory<real>& history);
        void set_metadata(const Run& run);
        void flush();
        void close() {
            if (is_open())
                flush();
            output_.reset();
        }

        [[nodiscard]] bool is_open() const noexcept { return output_ != nullptr; }
        [[nodiscard]] std::size_t frame_count() const noexcept { return frames_; }
        [[nodiscard]] std::size_t particle_count() const noexcept { return ids_.size(); }
        [[nodiscard]] bool has_velocities() const noexcept { return velocities_; }
        [[nodiscard]] std::span<const Id> ids() const noexcept { return ids_; }
    };
}

#include "hdf5_writer.tpp"
