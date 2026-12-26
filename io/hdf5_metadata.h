#pragma once

#include "simulation/record_validation.h"
#include "hdf5_schema.h"
#include <cstdint>
#include <concepts>
#include <utility>

namespace astro::io::detail {
    using HighFive::DataSet;
    using HighFive::File;
    using HighFive::Group;
    using id_type = particle::particle_id;

    /** Store flags and counters with the same widths on every platform. */
    struct write_fields {
        Group group;
        template<typename T> void operator()(const char* key, const T& value) {
            if (group.hasAttribute(key))
                group.getAttribute(key).write(value);
            else
                group.createAttribute(key, value);
        }
        void operator()(const char* key, bool value) { (*this)(key, std::uint8_t(value)); }
        void operator()(const char* key, std::size_t value) {
            operator()<std::uint64_t>(key, value);
        }
    };

    struct read_fields {
        Group group;
        template<typename T> void operator()(const char* key, T& value) const {
            auto attr = group.getAttribute(key);
            if (!attr.getSpace().getDimensions().empty())
                throw std::invalid_argument("Expected scalar HDF5 attribute");
            if constexpr (std::same_as<T, bool> || std::same_as<T, std::size_t>) {
                const auto number = attr.read<std::uint64_t>();
                if constexpr (std::same_as<T, bool>) {
                    if (number > 1)
                        throw std::invalid_argument("Invalid recording flag");
                } else if (!std::in_range<T>(number))
                    throw std::overflow_error("HDF5 count exceeds platform limits");
                value = static_cast<T>(number);
            } else
                value = attr.read<T>();
        }
    };

    /** Each field name is shared by the reader and writer. */
    inline void solver_fields(auto fields, auto& settings) {
        fields("name", settings.name);
        fields("method", settings.method);
        fields("initial_dt", settings.initial_dt);
        if (!settings.adaptive)
            return;
        auto& a = *settings.adaptive;
        fields("atol", a.atol);
        fields("rtol", a.rtol);
        fields("min_dt", a.min_dt);
        fields("max_dt", a.max_dt);
        fields("max_retries", a.max_retries);
        fields("controller", a.controller);
    }

    inline void recording_fields(auto fields, auto& settings) {
        fields("system_size", settings.system_size);
        fields("save_every", settings.save_every);
        fields("initial", settings.initial);
        fields("final", settings.final);
        fields("velocities", settings.velocities);
        if (settings.save_interval)
            fields("save_interval", *settings.save_interval);
    }

    inline void statistics(auto fields, auto& run) {
        fields("start_time", run.start_time);
        fields("end_time", run.end_time);
        fields("samples", run.samples);
        fields("accepted", run.counts.accepted);
        fields("rejected", run.counts.rejected);
        fields("evaluations", run.counts.evaluations);
        if (run.interrupted || fields.group.hasAttribute("interrupted"))
            fields("interrupted", run.interrupted);
    }

    /** Older schema 1 recordings used direct gravity and have neither attribute. */
    inline void gravity_method(read_fields fields, auto& config) {
        const bool method = fields.group.hasAttribute("solver");
        const bool angle = fields.group.hasAttribute("opening_angle");
        if (method != angle)
            throw std::invalid_argument("Incomplete gravity settings");
        if (!method)
            return;

        std::string name;
        fields("solver", name);
        fields("opening_angle", config.opening_angle);
        if (name == "BarnesHut")
            config.gravity = nbody::gravity_solver::barnes_hut;
        else if (name != "Direct")
            throw std::invalid_argument("Unknown gravity solver");
    }

    inline void gravity_method(write_fields fields, const auto& config) {
        const bool tree = config.gravity == nbody::gravity_solver::barnes_hut;
        fields("solver", std::string(tree ? "BarnesHut" : "Direct"));
        fields("opening_angle", config.opening_angle);
    }

    inline void physical_fields(auto gravity, auto units, auto& settings) {
        gravity("G", settings.gravity.G);
        gravity("softening", settings.gravity.softening);
        gravity_method(gravity, settings.gravity);
        units("length", settings.units.length);
        units("mass", settings.units.mass);
        units("time", settings.units.time);
    }

    template<math::floating_point real>
    void write_settings(File& file, const nbody::run_settings<real>& settings) {
        auto particles = file.getGroup(schema::particles);
        using body_type = nbody::recorded_particle<real>;
        const auto column = [&]<typename T>(const char* name, T body_type::* member) {
            std::vector<T> values;
            values.reserve(settings.particles.size());
            for (const auto& body : settings.particles)
                values.push_back(body.*member);
            particles.createDataSet(name, values);
        };
        column("name", &body_type::name);
        column("mass", &body_type::mass);
        column("radius", &body_type::radius);
        solver_fields(write_fields{file.createGroup(schema::solver)}, settings);
        auto recording = file.createGroup(schema::recording);
        recording_fields(write_fields{recording}, settings);
        if (!settings.save_times.empty())
            recording.createDataSet(schema::save_times, settings.save_times);
        physical_fields(write_fields{file.createGroup(schema::gravity)},
                        write_fields{file.createGroup(schema::units)}, settings);
    }

    inline std::size_t vector_length(const DataSet& data) {
        const auto dims = data.getDimensions();
        if (dims.size() != 1)
            throw std::invalid_argument("Expected a one-dimensional HDF5 dataset");
        return dims.front();
    }

    template<typename T> auto column(const Group& group, const char* key, std::size_t size) {
        const auto data = group.getDataSet(key);
        if (vector_length(data) != size)
            throw std::invalid_argument("Inconsistent particle column lengths");
        return data.read<std::vector<T>>();
    }

    template<math::floating_point real>
    auto read_settings(const File& file, std::span<const id_type> ids) {
        auto settings = std::make_shared<nbody::run_settings<real>>();
        const auto particles = file.getGroup(schema::particles);
        auto names = column<std::string>(particles, "name", ids.size());
        const auto masses = column<real>(particles, "mass", ids.size());
        const auto radii = column<real>(particles, "radius", ids.size());
        settings->particles.reserve(ids.size());
        for (std::size_t i = 0; i < ids.size(); ++i)
            settings->particles.push_back({ids[i], std::move(names[i]), masses[i], radii[i]});

        auto solver = file.getGroup(schema::solver);
        if (solver.hasAttribute("atol"))
            settings->adaptive.emplace();
        solver_fields(read_fields{solver}, *settings);
        const auto recording = file.getGroup(schema::recording);
        if (recording.hasAttribute("save_interval"))
            settings->save_interval.emplace();
        recording_fields(read_fields{recording}, *settings);
        if (recording.exist(schema::save_times)) {
            auto data = recording.getDataSet(schema::save_times);
            if (!vector_length(data))
                throw std::invalid_argument("Empty recording schedule");
            settings->save_times = data.read<std::vector<real>>();
        }
        physical_fields(read_fields{file.getGroup(schema::gravity)},
                        read_fields{file.getGroup(schema::units)}, *settings);
        nbody::detail::check_settings(*settings);
        return settings;
    }
}
