#pragma once

#include "hdf5_metadata.h"
#include "simulation/trajectory.h"

namespace io::detail {
    inline auto read_ids(const File& file) {
        unsigned version{};
        ReadFields{file.getGroup("/")}(schema::version_key, version);
        if (version != schema::version)
            throw std::invalid_argument("Unsupported trajectory schema");
        auto data = file.getDataSet(schema::ids);
        const auto size = vector_length(data);
        if (!size || data.getDataType() != HighFive::AtomicType<std::uint64_t>())
            throw std::invalid_argument("Expected unsigned 64-bit particle IDs");
        std::vector<Id> ids;
        ids.reserve(size);
        for (auto id : data.read<std::vector<std::uint64_t>>()) {
            if (!std::in_range<std::size_t>(id))
                throw std::overflow_error("Particle ID exceeds platform limits");
            ids.push_back({static_cast<std::size_t>(id)});
        }
        return ids;
    }

    template<math::Real real>
    Vec3SoA<real> coordinates(const Axes& axes, std::size_t offset, std::size_t rows,
                              std::size_t width, std::size_t slot = 0) {
        Vec3SoA<real> data;
        data.resize(rows * width);
        real* buffers[] = {data.x.data(), data.y.data(), data.z.data()};
        for (std::size_t i = 0; i < axes.size(); ++i)
            axes[i].select({offset, slot}, {rows, width}).read_raw(buffers[i]);
        return data;
    }

    template<math::Real real>
    std::optional<nbody::RunMetadata<real>> read_metadata(const File& file, std::span<const Id> ids,
                                                          std::size_t frames, bool velocities) {
        if (!file.exist(schema::statistics)) {
            for (auto key : {schema::solver, schema::recording, schema::gravity, schema::units,
                             "particles/name", "particles/mass", "particles/radius"})
                if (file.exist(key))
                    throw std::invalid_argument("Incomplete trajectory metadata");
            return std::nullopt;
        }
        nbody::RunMetadata<real> run{};
        run.settings = read_settings<real>(file, ids);
        statistics(ReadFields{file.getGroup(schema::statistics)}, run);
        nbody::detail::check_run(run, frames, velocities);
        return run;
    }
}
