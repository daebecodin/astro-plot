#pragma once

#include "hdf5_diagnostics.h"
#include "simulation/trajectory.h"

namespace astro::io::detail {
    inline auto read_ids(const File& file) {
        unsigned version{};
        read_fields{file.getGroup("/")}(schema::version_key, version);
        if (version != schema::version)
            throw std::invalid_argument("Unsupported trajectory schema");
        auto data = file.getDataSet(schema::ids);
        const auto size = vector_length(data);
        if (!size || data.getDataType() != HighFive::AtomicType<std::uint64_t>())
            throw std::invalid_argument("Expected unsigned 64-bit particle IDs");
        std::vector<id_type> ids;
        ids.reserve(size);
        for (auto id : data.read<std::vector<std::uint64_t>>()) {
            if (!std::in_range<std::size_t>(id))
                throw std::overflow_error("Particle ID exceeds platform limits");
            ids.push_back({static_cast<std::size_t>(id)});
        }
        return ids;
    }

    template<math::floating_point real>
    vec3_soa<real> coordinates(const axis_datasets& axes, std::size_t offset, std::size_t rows,
                              std::size_t width, std::size_t slot = 0) {
        vec3_soa<real> data;
        data.resize(rows * width);
        auto& [x, y, z] = data;
        real* buffers[] = {x.data(), y.data(), z.data()};
        for (std::size_t i = 0; i < axes.size(); ++i)
            axes[i].select({offset, slot}, {rows, width}).read_raw(buffers[i]);
        return data;
    }

    template<math::floating_point real>
    std::optional<nbody::run_metadata<real>> read_metadata(const File& file,
                                                           std::span<const id_type> ids,
                                                           std::size_t frames, bool velocities,
                                                           nbody::diagnostic_options diagnostics) {
        if (!file.exist(schema::statistics)) {
            for (auto key : {schema::solver, schema::recording, schema::gravity, schema::units,
                             "particles/name", "particles/mass", "particles/radius"})
                if (file.exist(key))
                    throw std::invalid_argument("Incomplete trajectory metadata");
            return std::nullopt;
        }
        nbody::run_metadata<real> run{};
        auto settings = read_settings<real>(file, ids);
        settings->diagnostics = diagnostics;
        run.settings = std::move(settings);
        statistics(read_fields{file.getGroup(schema::statistics)}, run);
        nbody::detail::check_run(run, frames, velocities);
        return run;
    }
}
