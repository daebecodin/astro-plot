#pragma once

#include "particle_batch.h"

namespace astro::particle
{
    /** Active slots and issued IDs can differ after erasure. Restore both on failure. */
    template<math::floating_point real>
    auto particle_batch<real>::insert_group(auto insert)
    {
        const auto count = size();
        const auto issued = slots_.size();
        try
        {
            return insert();
        }
        catch (...)
        {
            truncate(count);
            slots_.resize(issued);
            throw;
        }
    }

    /** Reserve once for the batch and return IDs in the same order as the inputs. */
    template<math::floating_point real>
    std::vector<particle_id> particle_batch<real>::add_many(std::size_t count, auto insert)
    {
        if (count > ids_.max_size() - size())
            throw std::length_error("Particle batch capacity exceeded");
        reserve(size() + count);
        return insert_group([&]
        {
            std::vector<particle_id> ids;
            ids.reserve(count);
            for (std::size_t i = 0; i < count; ++i)
                ids.push_back(insert(i));
            return ids;
        });
    }

    template<math::floating_point real>
    std::vector<particle_id> particle_batch<real>::add(std::span<const particle<real>> bodies)
    {
        return add_many(bodies.size(), [&](auto i) { return add(bodies[i]); });
    }

    template<math::floating_point real>
    std::vector<particle_id> particle_batch<real>::add(std::span<const orbital_body<real>> bodies)
    {
        if (!primary_)
            throw std::invalid_argument("Orbital initialization requires a primary");
        return add(*primary_, bodies);
    }

    template<math::floating_point real>
    std::vector<particle_id> particle_batch<real>::add(
        particle_id primary, std::span<const orbital_body<real>> bodies)
    {
        return add_many(bodies.size(), [&](auto i)
        {
            const auto& [body, orbit] = bodies[i];
            return add(primary, body, orbit);
        });
    }

    template<math::floating_point real>
    std::vector<particle_id> particle_batch<real>::add(
        particle_id primary, std::span<const body_properties> bodies,
        std::span<const math::orbit::orbital_elements<real, length_input>> orbits)
    {
        if (bodies.size() != orbits.size())
            throw std::invalid_argument("Each body requires one orbit");
        return add_many(bodies.size(), [&](auto i) { return add(primary, bodies[i], orbits[i]); });
    }
}
