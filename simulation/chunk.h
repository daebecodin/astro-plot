#pragma once

#include "math/vec3_soa.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace astro::nbody::detail
{
    /** Consecutive frames share coordinate buffers in the trajectory's particle order. */
    template<math::floating_point real>
    struct chunk_type
    {
        std::vector<real> times;
        vec3_soa<real> positions;
        vec3_soa<real> velocities;

        /** Budget one timestamp and three or six coordinates per particle per frame. */
        [[nodiscard]] static constexpr std::size_t capacity(std::size_t particles,
                                                           bool velocities) noexcept
        {
            constexpr std::size_t available = 8 * 1024 * 1024 / sizeof(real);
            constexpr std::size_t max_frames = 4096;
            const std::size_t components = velocities ? 6 : 3;
            if (particles > (available - 1) / components)
                return 1;
            return std::min(available / (1 + particles * components), max_frames);
        }

        /** Reserve timestamps last so their capacity signals that all fields are ready. */
        void reserve(std::size_t frames, std::size_t particles, bool record_velocities)
        {
            const auto entries = frames * particles;
            positions.reserve(entries);
            if (record_velocities)
                velocities.reserve(entries);
            times.reserve(frames);
        }

        /** Both storage destinations copy a borrowed sample into a reserved batch. */
        void append(real time, const auto& state, bool record_velocities)
        {
            const auto& [pos, vel] = state;
            positions.append(pos);
            if (record_velocities)
                velocities.append(vel);
            times.push_back(time);
        }

        /** Retain allocated storage for the next batch of output. */
        void clear()
        {
            times.clear();
            positions.resize(0);
            velocities.resize(0);
        }
    };
}
