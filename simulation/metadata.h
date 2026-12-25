#pragma once

#include "system/system.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace nbody
{
    /** Labels describe the supplied numerical values. Empty labels mean unspecified. */
    struct UnitLabels
    {
        std::string length, mass, time;

        bool operator==(const UnitLabels&) const = default;
    };

    template<math::Real real>
    struct RecordedParticle
    {
        particle::ParticleId id;
        std::string name;
        real mass, radius;
    };

    template<math::Real real>
    struct AdaptiveSettings
    {
        real atol, rtol, min_dt, max_dt;
        std::size_t max_retries;
        std::string controller;

        bool operator==(const AdaptiveSettings&) const = default;
    };

    /** Immutable settings shared by a recorder and its output without retaining the system. */
    template<math::Real real>
    struct RunSettings
    {
        std::string name, method;
        real initial_dt;
        std::optional<AdaptiveSettings<real>> adaptive;
        SystemConfig<real> gravity;
        UnitLabels units;
        std::size_t system_size;
        std::vector<RecordedParticle<real>> particles;
        std::size_t save_every;
        std::optional<real> save_interval;
        std::vector<real> save_times;
        bool velocities, initial, final;
    };

    struct RunCounts
    {
        std::size_t accepted{}, rejected{}, evaluations{};

        bool operator==(const RunCounts&) const = default;
    };

    /** Times bound the recorded run, even if boundary samples are disabled. */
    template<math::Real real>
    struct RunMetadata
    {
        std::shared_ptr<const RunSettings<real>> settings;
        real start_time, end_time;
        RunCounts counts{};
        std::size_t samples{};
    };

    namespace detail
    {
        inline RunCounts solver_counts(const auto& solver)
        {
            RunCounts counts{solver.get_nstep(), 0, solver.get_neval()};
            if constexpr (requires { solver.get_nreject(); })
                counts.rejected = solver.get_nreject();
            return counts;
        }

        inline std::string controller_name(const auto& solver)
        {
            if constexpr (requires { solver.get_controller(); })
            {
                using Controller = decltype(solver.get_controller());
                return solver.get_controller() == Controller::PRS23 ? "PRS23" : "Global";
            }
            return {};
        }

        template<math::Real real>
        auto adaptive_settings(const auto& solver) -> std::optional<AdaptiveSettings<real>>
        {
            if constexpr (requires { solver.get_atol(); })
            {
                return AdaptiveSettings<real>{
                    .atol = solver.get_atol(),
                    .rtol = solver.get_rtol(),
                    .min_dt = solver.get_dt_min(),
                    .max_dt = solver.get_dt_max(),
                    .max_retries = solver.get_max_retries(),
                    .controller = controller_name(solver)};
            }
            return std::nullopt;
        }

        template<math::Real real>
        auto recorded_particles(const particle::ParticleBatch<real>& bodies,
                                std::span<const particle::ParticleId> ids)
        {
            std::vector<RecordedParticle<real>> result;
            result.reserve(ids.size());
            for (const auto id : ids)
            {
                const auto i = bodies.slot_for(id);
                result.push_back({id, bodies.names()[i], bodies.masses()[i], bodies.radii()[i]});
            }
            return result;
        }

        template<math::Real real>
        auto run_settings(const System<real>& system, const auto& solver, const auto& recorder)
        {
            const auto& options = recorder.options();
            const auto& bodies = system.particles();
            return RunSettings<real>{
                .name = solver.get_name(),
                .method = solver.get_method(),
                .initial_dt = solver.get_dt(),
                .adaptive = adaptive_settings<real>(solver),
                .gravity = system.config(),
                .units = options.units,
                .system_size = bodies.size(),
                .particles = recorded_particles(bodies, recorder.ids()),
                .save_every = options.save_every,
                .save_interval = options.save_interval,
                .save_times = recorder.save_times(),
                .velocities = options.velocities,
                .initial = options.initial,
                .final = options.final};
        }
    }
}
