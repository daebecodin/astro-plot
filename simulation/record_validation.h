#pragma once

#include "metadata.h"
#include "math/error.h"
#include "math/physical_validation.h"
#include "ode/core/ode_validation.h"

#include <algorithm>
#include <span>
#include <stdexcept>

namespace astro::nbody::detail
{
    /** Validate chronological order within a selection and across chunk boundaries. */
    template<math::floating_point real>
    void check_times(std::span<const real> times, const real* previous = nullptr)
    {
        for (const auto& time : times)
        {
            if (!numeric::finite(time) || (previous && time <= *previous))
                throw std::invalid_argument("Trajectory times must be finite and increasing");
            previous = &time;
        }
    }

    inline void check_diagnostic_options(const diagnostic_options& options)
    {
        const auto& [every, timesteps, evaluations, rejections] = options;
        if (!every)
            throw std::invalid_argument("Invalid diagnostic interval");
        if (!timesteps && !evaluations && !rejections)
            throw std::invalid_argument("Select at least one diagnostic quantity");
    }

    template<math::floating_point real>
    void check_diagnostic_count(const run_metadata<real>& run, std::size_t size)
    {
        const auto every = run.settings->diagnostics.save_every;
        const auto expected = every ? run.counts.accepted / every : 0;
        if (size > expected || (!run.interrupted && size != expected))
            throw std::invalid_argument("Diagnostic count differs from accepted-step cadence");
    }

    inline void check_diagnostic_counts(run_counts counts, run_counts previous,
                                        const diagnostic_options& options)
    {
        if ((options.evaluations && counts.evaluations < previous.evaluations) ||
            (options.rejections && counts.rejected < previous.rejected))
            throw std::invalid_argument("Decreasing diagnostic counters");
    }

    inline void check_diagnostic_columns(const auto& samples, const diagnostic_options& options)
    {
        const auto& [times, timesteps, evaluations, rejections] = samples;
        const auto size = times.size();
        if (timesteps.size() != (options.timesteps ? size : 0) ||
            evaluations.size() != (options.evaluations ? size : 0) ||
            rejections.size() != (options.rejections ? size : 0))
            throw std::invalid_argument("Diagnostic columns differ from recording settings");
    }

    template<math::floating_point real>
    void check_diagnostic_history(const auto& samples)
    {
        const auto& [times, timesteps, evaluations, rejections] = samples;
        check_times<real>(times);
        for (const auto dt : timesteps)
            ode::check_timestep(dt);
        if (!std::ranges::is_sorted(evaluations) || !std::ranges::is_sorted(rejections))
            throw std::invalid_argument("Decreasing diagnostic counters");
    }

    /** A schedule or interval replaces the default every-step cadence. */
    inline void check_cadence(std::size_t every, const auto& interval, bool scheduled)
    {
        if (!every || (interval && !numeric::positive_finite(*interval)))
            throw std::invalid_argument("Recording intervals must be positive and finite");
        if ((interval && scheduled) || (every != 1 && (interval || scheduled)))
            throw std::invalid_argument("Select one recording cadence");
    }

    template<math::floating_point real>
    void check_settings(const run_settings<real>& settings)
    {
        if (!valid_config(settings.gravity) || settings.system_size < settings.particles.size())
            throw std::invalid_argument("Invalid recorded system");
        constexpr auto valid_particle = [](const auto& body)
        {
            return math::physical::valid_mass(body.mass) &&
                   math::physical::valid_radius(body.radius);
        };
        if (!std::ranges::all_of(settings.particles, valid_particle))
            throw std::invalid_argument("Invalid recorded particle");

        check_cadence(settings.save_every, settings.save_interval, !settings.save_times.empty());
        check_times<real>(settings.save_times);
        ode::check_timestep(settings.initial_dt);
        if (settings.adaptive)
        {
            const auto& a = *settings.adaptive;
            math::error::check_tolerances(a.atol, a.rtol);
            ode::check_timestep_bounds(a.min_dt, a.max_dt);
            if (!numeric::in_closed_range(settings.initial_dt, a.min_dt, a.max_dt))
                throw std::invalid_argument("Recorded timestep outside adaptive bounds");
        }
    }

    /** Empty runs and zero-step recordings can have equal endpoints. */
    template<math::floating_point real>
    void check_run(const run_metadata<real>& run, std::size_t frames, bool velocities)
    {
        if (!run.settings || run.samples != frames || run.settings->velocities != velocities)
            throw std::invalid_argument("Metadata does not match trajectory dimensions");
        if (!numeric::finite(run.start_time) || !numeric::finite(run.end_time) ||
            run.end_time < run.start_time)
            throw std::invalid_argument("Invalid recording time bounds");
    }
}
