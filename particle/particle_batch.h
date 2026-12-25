/**
 * @file particle_batch.h
 * @brief Ordered particle storage for constructing initial conditions.
 */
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
     * @brief Store particle properties and initial coordinates in matching slots.
     * @tparam real Floating-point type for physical quantities.
     *
     * IDs are local to one batch and survive changes to storage slots.
     * Reacquire borrowed views and slot indices after modifying the batch.
     */
    template<math::Real real = double>
    class ParticleBatch
    {
        public:
            /**
             * @brief Append a particle in the next storage slot.
             * @note If insertion throws, particle contents and IDs are preserved.
             * Reacquire views after an allocation failure because capacity may have changed.
             * @return A new ID that will never be reused within this batch.
             * @throws std::invalid_argument If the particle properties are invalid.
             */
            ParticleId add(const Particle<real>& particle);

            /**
             * @brief Remove a particle while preserving the order of survivors.
             * @return The former slot, or std::nullopt if the ID is absent.
             * @note Later slots shift down by one. Surviving IDs stay unchanged.
             */
            std::optional<std::size_t> erase(ParticleId id);

            /**
             * @brief Reserve room for n active particles without changing the batch size.
             * @throws std::length_error If the requested capacity exceeds a storage limit.
             * @throws std::bad_alloc If storage allocation fails.
             */
            void reserve(std::size_t n);

            /**
             * @brief Look up the current storage slot of a particle.
             * @throws std::out_of_range If the ID is unknown or has been erased.
             */
            [[nodiscard]] std::size_t slot_for(ParticleId id) const;

            /// Borrow the active IDs in storage order.
            [[nodiscard]] std::span<const ParticleId> ids() const noexcept;

            /// Borrow the names in storage order.
            [[nodiscard]] std::span<const std::string> names() const noexcept;

            /// Borrow the masses in storage order, including zero-mass tracers.
            [[nodiscard]] std::span<const real> masses() const noexcept;

            /// Borrow the physical radii in storage order.
            [[nodiscard]] std::span<const real> radii() const noexcept;

            /// Borrow the initial positions and velocities in storage order.
            [[nodiscard]] const ode::State<real>& initial_state() const noexcept;

            /// Return the number of active particles.
            [[nodiscard]] std::size_t size() const noexcept;

        private:
            void insert_at(ParticleId id, const Particle<real>& body, std::size_t slot);
            void invalidate(ParticleId id, std::size_t slot);
            void reserve_ids(std::size_t extra);
            void append(ParticleId id, const Particle<real>& body);
            void truncate(std::size_t slot);
            void erase_fields(std::size_t slot);

            /// Return the active slot, or std::nullopt for an unknown or erased ID.
            [[nodiscard]] std::optional<std::size_t> find_slot(ParticleId id) const noexcept;

            std::vector<ParticleId> ids_; ///< Active IDs indexed by storage slot.
            std::vector<std::string> names_;
            std::vector<real> masses_;
            std::vector<real> radii_;
            ode::State<real> initial_state_;

            /// Indexed by ID. Its length gives the next ID to issue.
            std::vector<std::size_t> slots_;

            /// Mark an erased ID without shifting later IDs.
            static constexpr std::size_t invalid_slot =
                std::numeric_limits<std::size_t>::max();
    };

    /// Return true when the batch has no active particles.
    template<math::Real real>
    [[nodiscard]] bool is_empty(const ParticleBatch<real>& batch) noexcept;

    /**
     * @brief Reconstruct a particle by value from its initial conditions.
     * @throws std::out_of_range If the ID is unknown or has been erased.
     */
    template<math::Real real>
    [[nodiscard]] Particle<real> get_particle(const ParticleBatch<real>& batch, ParticleId id);
}

#include "particle_batch.tpp"
