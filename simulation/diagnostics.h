#pragma once

#include "metadata.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace astro::nbody
{
    /** Zero disables sampling. Enabled columns share one accepted-step cadence. */
    struct diagnostic_options
    {
        std::size_t save_every = 0;
        bool timesteps = true;
        bool evaluations = true;
        bool rejections = true;

        bool operator==(const diagnostic_options&) const = default;
    };

    /** Counts include retries and accumulate over recorded segments of the same session. */
    template<math::floating_point real>
    struct diagnostic_history
    {
        std::vector<real> times, timesteps;
        std::vector<std::size_t> evaluations, rejections;

        void append(real time, real dt, run_counts counts, const diagnostic_options& options)
        {
            const auto size = times.size();
            if (size && (time <= times.back() || options.timesteps != !timesteps.empty() ||
                         options.evaluations != !evaluations.empty() ||
                         options.rejections != !rejections.empty()))
                throw std::invalid_argument("Inconsistent diagnostic history");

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
