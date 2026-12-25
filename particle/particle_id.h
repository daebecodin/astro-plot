#pragma once

#include <compare>
#include <cstddef>

namespace particle
{
    /** Stable within one batch, independent of the current storage slot. */
    struct ParticleId
    {
        std::size_t value {};

        constexpr auto operator<=>(const ParticleId&) const = default;
    };
}
