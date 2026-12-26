#pragma once

#include <compare>
#include <cstddef>

namespace astro::particle
{
    /** Stable within one batch, independent of the current storage slot. */
    struct particle_id
    {
        std::size_t value {};

        constexpr auto operator<=>(const particle_id&) const = default;
    };
}
