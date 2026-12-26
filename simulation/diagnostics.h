#pragma once

#include "record_validation.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace astro::nbody
{
    /** Counts include retries and accumulate over recorded segments of the same session. */
    template<math::floating_point real>
    struct diagnostic_history
    {
        std::vector<real> times, timesteps;
        std::vector<std::size_t> evaluations, rejections;

        void clear() noexcept
        {
            times.clear();
            timesteps.clear();
            evaluations.clear();
            rejections.clear();
        }

        void reserve(std::size_t size, const diagnostic_options& options)
        {
            if (options.timesteps) timesteps.reserve(size);
            if (options.evaluations) evaluations.reserve(size);
            if (options.rejections) rejections.reserve(size);
            times.reserve(size);
        }

        [[nodiscard]] run_counts last_counts() const noexcept
        {
            return {.rejected = rejections.empty() ? 0 : rejections.back(),
                    .evaluations = evaluations.empty() ? 0 : evaluations.back()};
        }

        void append(real time, real dt, run_counts counts, const diagnostic_options& options)
        {
            const auto size = times.size();
            detail::check_diagnostic_options(options);
            detail::check_diagnostic_columns(*this, options);
            detail::check_times<real>({&time, 1}, size ? &times.back() : nullptr);
            if (options.timesteps)
                ode::check_timestep(dt);
            detail::check_diagnostic_counts(counts, last_counts(), options);

            /* Roll back partially appended columns if a vector allocation fails. */
            try
            {
                if (options.timesteps)
                    timesteps.push_back(dt);
                if (options.evaluations)
                    evaluations.push_back(counts.evaluations);
                if (options.rejections)
                    rejections.push_back(counts.rejected);
                times.push_back(time);
            }
            catch (...)
            {
                if (timesteps.size() > size) timesteps.pop_back();
                if (evaluations.size() > size) evaluations.pop_back();
                if (rejections.size() > size) rejections.pop_back();
                throw;
            }
        }
    };
}
