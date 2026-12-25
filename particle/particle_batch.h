/** @file */
#pragma once

#include "particle_validation.h"
#include "particle_id.h"
#include "ode/core/ode_state.h"

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace particle
{
    /**
     * A batch owns its initial conditions. IDs are local and stable across slot changes.
     * Reacquire views and slot indices after modifying the batch.
     */
    template<math::Real real = double>
    class ParticleBatch
    {
        public:
            /**
             * Append with a fresh ID that this batch never reuses. Failure preserves particles and
             * IDs, but an allocation attempt can invalidate borrowed views.
             */
            ParticleId add(const Particle<real>& particle);

            /**
             * Return the former slot or nullopt. Later slots shift down in order and IDs stay
             * stable.
             */
            std::optional<std::size_t> erase(ParticleId id);

            /** Reserve space for n active particles without changing the size. */
            void reserve(std::size_t n);

            /** Unknown or erased IDs throw std::out_of_range. */
            [[nodiscard]] std::size_t slot_for(ParticleId id) const;

            /** Borrow the active IDs in storage order. */
            [[nodiscard]] std::span<const ParticleId> ids() const noexcept { return ids_; }

            /** Borrow the names in storage order. */
            [[nodiscard]] std::span<const std::string> names() const noexcept { return names_; }

            /** Borrow the masses in storage order, including zero-mass tracers. */
            [[nodiscard]] std::span<const real> masses() const noexcept { return masses_; }

            /** Borrow the physical radii in storage order. */
            [[nodiscard]] std::span<const real> radii() const noexcept { return radii_; }

            /** Borrow the initial positions and velocities in storage order. */
            [[nodiscard]] const ode::State<real>& initial_state() const noexcept { return initial_state_; }

            /** Return the number of active particles. */
            [[nodiscard]] std::size_t size() const noexcept { return ids_.size(); }

        private:
            /* Insertion and rollback keep every particle field at the same length. */
            void insert_at(ParticleId id, const Particle<real>& body, std::size_t slot);
            void invalidate(ParticleId id, std::size_t slot);
            void reserve_ids(std::size_t extra);
            void append(ParticleId id, const Particle<real>& body);
            void truncate(std::size_t slot);
            void erase_fields(std::size_t slot);

            /** Return the active slot, or std::nullopt for an unknown or erased ID. */
            [[nodiscard]] std::optional<std::size_t> find_slot(ParticleId id) const noexcept;

            /* For each active slot i, slots_[ids_[i].value] == i. Erased IDs have no active slot. */
            std::vector<ParticleId> ids_; /**< Active IDs indexed by storage slot. */
            std::vector<std::string> names_;
            std::vector<real> masses_;
            std::vector<real> radii_;
            ode::State<real> initial_state_;

            /** Indexed by ID. Its length gives the next ID to issue. */
            std::vector<std::size_t> slots_;

            /** Mark an erased ID without shifting later IDs. */
            static constexpr std::size_t invalid_slot =
                std::numeric_limits<std::size_t>::max();
    };

    /** Return true when the batch has no active particles. */
    template<math::Real real>
    [[nodiscard]] bool is_empty(const ParticleBatch<real>& batch) noexcept;

    /** Copy the initial particle. Unknown or erased IDs throw std::out_of_range. */
    template<math::Real real>
    [[nodiscard]] Particle<real> get_particle(const ParticleBatch<real>& batch, ParticleId id);
}

#include "particle_batch.tpp"
