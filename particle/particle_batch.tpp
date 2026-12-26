/** @file */
#pragma once

#include "particle_batch.h"
#include <stdexcept>

namespace astro::particle
{
    /** Check the remaining capacity before adding extra to avoid unsigned overflow. */
    template<math::floating_point real>
    void particle_batch<real>::reserve_ids(std::size_t extra)
    {
        if (extra > slots_.max_size() - slots_.size())
            throw std::length_error("Particle ID capacity exceeded");

        slots_.reserve(slots_.size() + extra);
    }

    /** Append to the same slot in every field. The caller updates the ID lookup last. */
    template<math::floating_point real>
    void particle_batch<real>::append(particle_id id, const particle<real>& body)
    {
        const auto& [name, mass, radius, position, velocity] = body;
        auto& [pos, vel] = initial_state_;
        ids_.push_back(id);
        names_.push_back(name);
        masses_.push_back(mass);
        radii_.push_back(radius);
        pos.push_back(position);
        vel.push_back(velocity);
    }

    /** Restore the old length of every field, including those already extended by append(). */
    template<math::floating_point real>
    void particle_batch<real>::truncate(std::size_t slot)
    {
        ids_.resize(slot);
        names_.resize(slot);
        masses_.resize(slot);
        radii_.resize(slot);
        initial_state_.resize(slot);
    }

    /** Erase the same slot from all ten arrays so each surviving row still describes one particle. */
    template<math::floating_point real>
    void particle_batch<real>::erase_fields(std::size_t slot)
    {
        auto& [pos, vel] = initial_state_;
        auto& [x, y, z] = pos;
        auto& [vx, vy, vz] = vel;

        const auto erase_at = [slot](auto&... fields)
        {
            (fields.erase(fields.begin() + slot), ...);
        };
        erase_at(ids_, names_, masses_, radii_, x, y, z, vx, vy, vz);
    }

    /** Only the difference between requested and active counts needs fresh IDs. */
    template<math::floating_point real>
    void particle_batch<real>::reserve(std::size_t n)
    {
        if (n <= size())
            return;

        /* Erased IDs still occupy entries in the lookup table. */
        reserve_ids(n - size());
        ids_.reserve(n);
        names_.reserve(n);
        masses_.reserve(n);
        radii_.reserve(n);
        initial_state_.reserve(n);
    }

    /** Publish the ID only once its name, physical properties and coordinates are in place. */
    template<math::floating_point real>
    void particle_batch<real>::insert_at(particle_id id, const particle<real>& body,
                                         std::size_t slot)
    {
        try
        {
            append(id, body);
            slots_.push_back(slot);
        }
        catch (...)
        {
            /* Undo partial appends. The ID mapping is appended last. */
            truncate(slot);
            throw;
        }
    }

    /** Retire the erased ID and repair the reverse lookup for the shifted suffix. */
    template<math::floating_point real>
    void particle_batch<real>::invalidate(particle_id id, std::size_t slot)
    {
        slots_[id.value] = invalid_slot;
        for (std::size_t i = slot; i < size(); ++i)
            slots_[ids_[i].value] = i;
    }

    /** Use the number of IDs ever issued so an erased ID can never refer to a new particle. */
    template<math::floating_point real>
    particle_id particle_batch<real>::add(const particle<real>& body)
    {
        if (!valid_particle(body))
            throw std::invalid_argument("Invalid particle properties");

        const particle_id id{slots_.size()};
        insert_at(id, body, size());
        return id;
    }

    /** An out-of-range ID was never issued here. An invalid slot means the ID was erased. */
    template<math::floating_point real>
    std::optional<std::size_t> particle_batch<real>::find_slot(particle_id id) const noexcept
    {
        if (id.value >= slots_.size())
            return std::nullopt;

        const auto slot = slots_[id.value];
        if (slot == invalid_slot)
            return std::nullopt;

        return slot;
    }

    /** Require a live particle for operations that cannot return an empty result. */
    template<math::floating_point real>
    std::size_t particle_batch<real>::slot_for(particle_id id) const
    {
        const auto slot = find_slot(id);
        if (!slot)
            throw std::out_of_range("Unknown particle ID");

        return *slot;
    }

    /** Resolve the ID before moving any fields. An absent ID leaves the batch unchanged. */
    template<math::floating_point real>
    std::optional<std::size_t> particle_batch<real>::erase(particle_id id)
    {
        const auto result = find_slot(id);
        if (!result)
            return std::nullopt;

        const auto slot = *result;
        erase_fields(slot);

        invalidate(id, slot);
        if (primary_ == id)
            primary_.reset();

        return slot;
    }

    /** Count active particles even if the ID table still contains retired entries. */
    template<math::floating_point real>
    bool is_empty(const particle_batch<real>& batch) noexcept
    {
        return batch.size() == 0;
    }

    /** Use one slot for all fields and return an independent copy of the initial conditions. */
    template<math::floating_point real>
    particle<real> get_particle(const particle_batch<real>& batch, particle_id id)
    {
        const auto slot = batch.slot_for(id);
        const auto& [pos, vel] = batch.initial_state();
        return {batch.names()[slot], batch.masses()[slot], batch.radii()[slot], pos.at(slot),
                vel.at(slot)};
    }
}
