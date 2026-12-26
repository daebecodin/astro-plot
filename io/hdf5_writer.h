#pragma once

#include "hdf5_diagnostics.h"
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

namespace astro::io {
    struct hdf5_options {
        unsigned compression = 0; /**< Zero disables deflate. Levels 1 through 9 enable it. */
        bool overwrite = false;
        bool flush_on_record = true;

        bool operator==(const hdf5_options&) const = default;
    };

    /** One recording per file. Keep HighFive operations on one I/O thread. */
    template<math::floating_point real = double>
    class hdf5_writer {
        using chunk_type = nbody::detail::chunk_type<real>;
        using id_type = particle::particle_id;
        using run_type = nbody::run_metadata<real>;
        using File = HighFive::File;

        /** Closing releases all handles and buffers but preserves the recording summary. */
        struct output_state {
            File file;
            hdf5_options options;
            detail::datasets_type datasets;
            chunk_type chunk;
            std::optional<detail::diagnostic_datasets> diagnostics;
            nbody::diagnostic_history<real> pending;
            std::size_t diagnostics_written{};
            std::optional<real> last_diagnostic;
            nbody::run_counts last_counts{};
            std::optional<run_type> run;
            std::size_t capacity{};
            real last{};
            std::optional<HighFive::Group> statistics;
            bool dirty{};

            std::size_t diagnostic_count() const noexcept {
                return diagnostics_written + pending.times.size();
            }
        };

        std::unique_ptr<output_state> output_;
        std::vector<id_type> ids_;
        std::size_t frames_{};
        bool velocities_{};

        output_state& active() {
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

        void take(hdf5_writer& other) noexcept {
            output_ = std::move(other.output_);
            ids_ = std::exchange(other.ids_, {});
            frames_ = std::exchange(other.frames_, 0);
            velocities_ = std::exchange(other.velocities_, false);
        }

        void create_datasets(output_state& out);
        void write_batch(const chunk_type& chunk);
        void drain(output_state& out);
        void create_diagnostics(output_state& out, const nbody::diagnostic_options& options);
        void prepare_diagnostics(output_state& out, const nbody::diagnostic_options& options);
        void write_batch(const nbody::diagnostic_history<real>& samples);
        void drain_diagnostics(output_state& out);

    public:
        explicit hdf5_writer(const std::filesystem::path& path, hdf5_options options = {}) {
            if (options.compression > 9)
                throw std::invalid_argument("Invalid HDF5 compression level");
            auto mode = options.overwrite ? File::Overwrite : File::Excl;
            output_ = std::make_unique<output_state>(File(path.string(), mode), options);
        }

        hdf5_writer(hdf5_writer&& other) noexcept { take(other); }

        hdf5_writer& operator=(hdf5_writer&& other) {
            if (this != &other) {
                close();
                take(other);
            }
            return *this;
        }

        ~hdf5_writer() noexcept {
            try { close(); }
            catch (...) { /* Explicit close reports delayed errors. */ }
        }

        void initialize(std::span<const id_type> ids, bool velocities);
        void append(real time, const ode::state<real>& state);
        void append_diagnostic(real time, real dt, nbody::run_counts counts,
                               const nbody::diagnostic_options& options);
        void write(const nbody::trajectory<real>& history);
        void set_metadata(const run_type& run);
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
        [[nodiscard]] std::span<const id_type> ids() const noexcept { return ids_; }
    };
}

#include "hdf5_writer.tpp"
