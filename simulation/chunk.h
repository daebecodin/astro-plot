#pragma once

#include "math/vec3_soa.h"

namespace nbody::detail
{
    /** Consecutive frames share coordinate buffers in the trajectory's particle order. */
    template<math::Real real>
    struct Chunk
    {
        std::vector<real> times;
        Vec3SoA<real> positions;
        Vec3SoA<real> velocities;

        /** Reserve timestamps last so their capacity signals that all fields are ready. */
        void reserve(std::size_t frames, std::size_t particles, bool record_velocities)
        {
            const auto entries = frames * particles;
            positions.reserve(entries);
            if (record_velocities)
                velocities.reserve(entries);
            times.reserve(frames);
        }
    };
}
