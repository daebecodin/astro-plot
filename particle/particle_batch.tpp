/** @file */
#pragma once

#include "particle_batch.h"
#include <stdexcept>

namespace particle
{
    /** Check the remaining capacity before adding extra to avoid unsigned overflow. */
    template<math::Real real>
    void ParticleBatch<real>::reserve_ids(std::size_t extra)
    {
        if (extra > slots_.max_size() - slots_.size())
            throw std::length_error("Particle ID capacity exceeded");

        slots_.reserve(slots_.size() + extra);
    }

    /** Append to the same slot in every field. The caller updates the ID lookup last. */
    template<math::Real real>
    void ParticleBatch<real>::append(ParticleId id, const Particle<real>& body)
    {
        auto& [pos, vel] = initial_state_;
        ids_.push_back(id);
        names_.push_back(body.name);
        masses_.push_back(body.mass);
        radii_.push_back(body.radius);
        pos.push_back(body.position);
        vel.push_back(body.velocity);
    }

    /** Restore the old length of every field, including those already extended by append(). */
    template<math::Real real>
    void ParticleBatch<real>::truncate(std::size_t slot)
    {
        ids_.resize(slot);
        names_.resize(slot);
        masses_.resize(slot);
        radii_.resize(slot);
        initial_state_.resize(slot);
    }

    /** Erase the same slot from all ten arrays so each surviving row still describes one particle. */
    template<math::Real real>
    void ParticleBatch<real>::erase_fields(std::size_t slot)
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
    template<math::Real real>
    void ParticleBatch<real>::reserve(std::size_t n)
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
    template<math::Real real>
    void ParticleBatch<real>::insert_at(ParticleId id, const Particle<real>& body, std::size_t slot)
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
    template<math::Real real>
    void ParticleBatch<real>::invalidate(ParticleId id, std::size_t slot)
    {
        slots_[id.value] = invalid_slot;
        for (std::size_t i = slot; i < size(); ++i)
            slots_[ids_[i].value] = i;
    }

    /** Use the number of IDs ever issued so an erased ID can never refer to a new particle. */
    template<math::Real real>
    ParticleId ParticleBatch<real>::add(const Particle<real>& body)
    {
        if (!valid_particle(body))
            throw std::invalid_argument("Invalid particle properties");

        const ParticleId id{slots_.size()};
        insert_at(id, body, size());
        return id;
    }

    /** An out-of-range ID was never issued here. An invalid slot means the ID was erased. */
    template<math::Real real>
    std::optional<std::size_t> ParticleBatch<real>::find_slot(ParticleId id) const noexcept
    {
        if (id.value >= slots_.size())
            return std::nullopt;

        const auto slot = slots_[id.value];
        if (slot == invalid_slot)
            return std::nullopt;

        return slot;
    }

    /** Require a live particle for operations that cannot return an empty result. */
    template<math::Real real>
    std::size_t ParticleBatch<real>::slot_for(ParticleId id) const
    {
        const auto slot = find_slot(id);
        if (!slot)
            throw std::out_of_range("Unknown particle ID");

        return *slot;
    }

    /** Resolve the ID before moving any fields. An absent ID leaves the batch unchanged. */
    template<math::Real real>
    std::optional<std::size_t> ParticleBatch<real>::erase(ParticleId id)
    {
        const auto result = find_slot(id);
        if (!result)
            return std::nullopt;

        const auto slot = *result;
        erase_fields(slot);

        invalidate(id, slot);

        return slot;
    }

    /** Count active particles even if the ID table still contains retired entries. */
    template<math::Real real>
    bool is_empty(const ParticleBatch<real>& batch) noexcept
    {
        return batch.size() == 0;
    }

    /** Use one slot for all fields and return an independent copy of the initial conditions. */
    template<math::Real real>
    Particle<real> get_particle(const ParticleBatch<real>& batch, ParticleId id)
    {
        const auto slot = batch.slot_for(id);
        const auto& [pos, vel] = batch.initial_state();
        return {batch.names()[slot], batch.masses()[slot], batch.radii()[slot], pos.at(slot), vel.at(slot)};
    }
}
