#pragma once

#include "system/system.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace astro::nbody
{
    /** Labels describe the supplied numerical values. Empty labels mean unspecified. */
    struct unit_labels
    {
        std::string length, mass, time;

        bool operator==(const unit_labels&) const = default;
    };

    template<math::floating_point real>
    struct recorded_particle
    {
        particle::particle_id id;
        std::string name;
        real mass, radius;
    };

    template<math::floating_point real>
    struct adaptive_settings
    {
        real atol, rtol, min_dt, max_dt;
        std::size_t max_retries;
        std::string controller;

        bool operator==(const adaptive_settings&) const = default;
    };

    /** Zero disables sampling. Enabled columns share one accepted-step cadence. */
    struct diagnostic_options
    {
        std::size_t save_every = 0;
        bool timesteps = true;
        bool evaluations = true;
        bool rejections = true;

        bool operator==(const diagnostic_options&) const = default;
    };

    /** Immutable settings shared by a recorder and its output without retaining the system. */
    template<math::floating_point real>
    struct run_settings
    {
        std::string name, method;
        real initial_dt;
        std::optional<adaptive_settings<real>> adaptive;
        system_config<real> gravity;
        unit_labels units;
        std::size_t system_size;
        std::vector<recorded_particle<real>> particles;
        std::size_t save_every;
        std::optional<real> save_interval;
        std::vector<real> save_times;
        bool velocities, initial, final;
        diagnostic_options diagnostics{};
    };

    struct run_counts
    {
        std::size_t accepted{}, rejected{}, evaluations{};

        bool operator==(const run_counts&) const = default;
    };

    /** Times bound the recorded run, even if boundary samples are disabled. */
    template<math::floating_point real>
    struct run_metadata
    {
        std::shared_ptr<const run_settings<real>> settings;
        real start_time, end_time;
        run_counts counts{};
        std::size_t samples{};
        bool interrupted{};
    };

    namespace detail
    {
        inline run_counts solver_counts(const auto& solver)
        {
            run_counts counts{solver.get_nstep(), 0, solver.get_neval()};
            if constexpr (requires { solver.get_nreject(); })
                counts.rejected = solver.get_nreject();
            return counts;
        }

        inline std::string controller_name(const auto& solver)
        {
            if constexpr (requires { solver.get_controller(); })
            {
                using controller = decltype(solver.get_controller());
                return solver.get_controller() == controller::prs23 ? "PRS23" : "Global";
            }
            return {};
        }

        template<math::floating_point real>
        auto make_adaptive_settings(const auto& solver) -> std::optional<adaptive_settings<real>>
        {
            if constexpr (requires { solver.get_atol(); })
            {
                return adaptive_settings<real>{
                    .atol = solver.get_atol(),
                    .rtol = solver.get_rtol(),
                    .min_dt = solver.get_dt_min(),
                    .max_dt = solver.get_dt_max(),
                    .max_retries = solver.get_max_retries(),
                    .controller = controller_name(solver)};
            }
            return std::nullopt;
        }

        template<math::floating_point real>
        auto recorded_particles(const particle::particle_batch<real>& bodies,
                                std::span<const particle::particle_id> ids)
        {
            std::vector<recorded_particle<real>> result;
            result.reserve(ids.size());
            for (const auto id : ids)
            {
                const auto i = bodies.slot_for(id);
                result.push_back({id, bodies.names()[i], bodies.masses()[i], bodies.radii()[i]});
            }
            return result;
        }

        /** A label override must agree with the physical units used to compute gravity. */
        inline unit_labels recording_units(std::optional<astro::unit_system> units,
                                           const unit_labels& labels)
        {
            if (!units || units->is_normalized())
                return labels;

            const auto& [length, mass, time] = *units;
            unit_labels result{std::string(length.symbol), std::string(mass.symbol),
                               std::string(time.symbol)};
            if (labels != unit_labels{} && labels != result)
                throw std::invalid_argument("Recording labels conflict with particle units");
            return result;
        }

        template<math::floating_point real>
        auto make_run_settings(const system<real>& system, const auto& solver, const auto& recorder)
        {
            const auto& options = recorder.options();
            const auto& bodies = system.particles();
            return run_settings<real>{
                .name = solver.get_name(),
                .method = solver.get_method(),
                .initial_dt = solver.get_dt(),
                .adaptive = make_adaptive_settings<real>(solver),
                .gravity = system.config(),
                .units = recording_units(bodies.units(), options.units),
                .system_size = bodies.size(),
                .particles = recorded_particles(bodies, recorder.ids()),
                .save_every = options.save_every,
                .save_interval = recorder.save_interval(),
                .save_times = recorder.save_times(),
                .velocities = options.velocities,
                .initial = options.initial,
                .final = options.final,
                .diagnostics = options.resolved_diagnostics()};
        }
    }
}
