#pragma once

#include <compare>
#include <cstddef>

namespace particle
{
    /**
     * @brief Stable particle identifier within a batch.
     * @details Independent of the particle's storage slot.
     */
    struct ParticleId
    {
        std::size_t value {};

        constexpr auto operator<=>(const ParticleId&) const = default;
    };
}
