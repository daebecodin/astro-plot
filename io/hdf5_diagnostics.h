#pragma once

#include "hdf5_metadata.h"
#include "simulation/diagnostics.h"
#include <algorithm>

namespace astro::io::detail {
    inline constexpr std::size_t diagnostic_capacity = 4096;

    template<typename T>
    DataSet create_column(Group& group, const char* name, unsigned compression) {
        return create_series<T>(group, name, {diagnostic_capacity}, compression);
    }

    template<math::floating_point real>
    diagnostic_datasets create_diagnostics(File& file, const nbody::diagnostic_options& options,
                                           unsigned compression) {
        namespace key = schema::diagnostic;
        const auto& [every, timesteps, evaluations, rejections] = options;
        auto group = file.createGroup(schema::diagnostics);
        write_fields{group}(key::save_every, every);

        diagnostic_datasets data{every, create_column<real>(group, key::time, compression)};
        if (timesteps)
            data.timesteps = create_column<real>(group, key::timestep, compression);
        if (evaluations)
            data.evaluations = create_column<std::uint64_t>(group, key::evaluations, compression);
        if (rejections)
            data.rejections = create_column<std::uint64_t>(group, key::rejections, compression);
        return data;
    }

    inline nbody::diagnostic_options diagnostic_settings(const diagnostic_datasets& data) {
        return {data.save_every, data.timesteps.has_value(), data.evaluations.has_value(),
                data.rejections.has_value()};
    }

    template<typename T>
    void write_column(DataSet& column, std::size_t offset, const std::vector<T>& values) {
        column.resize({offset + values.size()});
        column.select({offset}, {values.size()}).write_raw(values.data());
    }

    /* Publish timestamps after all selected values for this batch. */
    template<math::floating_point real>
    void write_diagnostics(diagnostic_datasets& data, std::size_t offset,
                           const nbody::diagnostic_history<real>& samples) {
        const auto& [times, timesteps, evaluations, rejections] = samples;
        if (data.timesteps)
            write_column(*data.timesteps, offset, timesteps);
        if (data.evaluations)
            write_column(*data.evaluations, offset, evaluations);
        if (data.rejections)
            write_column(*data.rejections, offset, rejections);
        write_column(data.times, offset, times);
    }

    inline std::size_t diagnostic_interval(const Group& group) {
        constexpr auto key = schema::diagnostic::save_every;
        if (!group.hasAttribute(key))
            throw std::invalid_argument("Missing diagnostic interval");
        std::size_t every{};
        read_fields{group}(key, every);
        return every;
    }

    inline DataSet open_diagnostic_times(const Group& group, const HighFive::DataType& type) {
        constexpr auto key = schema::diagnostic::time;
        if (!group.exist(key))
            throw std::invalid_argument("Missing diagnostic times");
        auto times = group.getDataSet(key);
        if (times.getDataType() != type)
            throw std::invalid_argument("Invalid diagnostic time type");
        return times;
    }

    inline std::optional<DataSet> open_column(const Group& group, const char* name,
                                              const HighFive::DataType& type, std::size_t size) {
        if (!group.exist(name))
            return std::nullopt;
        auto column = group.getDataSet(name);
        if (vector_length(column) != size || column.getDataType() != type)
            throw std::invalid_argument("Inconsistent diagnostic dimensions or type");
        return column;
    }

    inline std::optional<diagnostic_datasets> open_diagnostics(
        const File& file, const HighFive::DataType& type) {
        if (!file.exist(schema::diagnostics))
            return std::nullopt;

        namespace key = schema::diagnostic;
        const auto group = file.getGroup(schema::diagnostics);
        const HighFive::AtomicType<std::uint64_t> counter;
        diagnostic_datasets data{diagnostic_interval(group), open_diagnostic_times(group, type)};
        const auto size = vector_length(data.times);
        data.timesteps = open_column(group, key::timestep, type, size);
        data.evaluations = open_column(group, key::evaluations, counter, size);
        data.rejections = open_column(group, key::rejections, counter, size);
        nbody::detail::check_diagnostic_options(diagnostic_settings(data));
        return data;
    }

    inline std::vector<std::size_t> read_counts(const DataSet& column, std::size_t offset,
                                                 std::size_t count) {
        const auto selection = column.select({offset}, {count});
        if constexpr (sizeof(std::size_t) < sizeof(std::uint64_t)) {
            auto values = selection.read<std::vector<std::uint64_t>>();
            if (!std::ranges::all_of(values, [](auto n) { return std::in_range<std::size_t>(n); }))
                throw std::invalid_argument("Invalid diagnostic counters");
            return {values.begin(), values.end()};
        }
        return selection.read<std::vector<std::size_t>>();
    }

    template<math::floating_point real>
    nbody::diagnostic_history<real> read_diagnostics(const diagnostic_datasets& data,
                                                     std::size_t offset, std::size_t count) {
        nbody::diagnostic_history<real> samples;
        auto& [times, timesteps, evaluations, rejections] = samples;
        times = data.times.select({offset}, {count}).read<std::vector<real>>();
        if (data.timesteps)
            timesteps = data.timesteps->select({offset}, {count}).read<std::vector<real>>();
        if (data.evaluations)
            evaluations = read_counts(*data.evaluations, offset, count);
        if (data.rejections)
            rejections = read_counts(*data.rejections, offset, count);
        nbody::detail::check_diagnostic_history<real>(samples);
        return samples;
    }
}
