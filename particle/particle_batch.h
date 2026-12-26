/** @file */
#pragma once

#include "particle_validation.h"
#include "math/units.h"
#include "math/orbit.h"
#include "particle_id.h"
#include "ode/core/ode_state.h"

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace astro::particle
{
    /**
     * A batch owns its initial conditions. IDs are local and stable across slot changes.
     * Reacquire views and slot indices after modifying the batch.
     */
    template<math::floating_point real = double>
    class particle_batch
    {
        public:
            particle_batch() = default;

            /** Inputs already use these units. Omitted units imply SI. */
            explicit particle_batch(astro::unit_system units) : units_(units) {}

            particle_batch(astro::unit_system scales, const body_properties& primary)
                : particle_batch(scales)
            {
                set_primary(primary);
            }

            [[nodiscard]] auto units() const noexcept { return units_; }

            /**
             * Append with a fresh ID that this batch never reuses. Failure preserves particles and
             * IDs, but an allocation attempt can invalidate borrowed views.
             */
            particle_id add(const particle<real>& particle);

            /** Select an existing particle or insert a new primary once. */
            particle_id set_primary(particle_id id);
            particle_id set_primary(const body_properties& body);

            template<std::same_as<particle<real>> body_type>
            particle_id set_primary(const body_type& body);

            [[nodiscard]] auto primary() const noexcept { return primary_; }

            template<typename Axis = length_input>
            particle_id add(const body_properties& body,
                            const math::orbit::orbital_elements<real, Axis>& orbit);

            template<typename Axis = length_input>
            particle_id add(particle_id primary, const body_properties& body,
                            const math::orbit::orbital_elements<real, Axis>& orbit);

            /** The relative orbit describes the second body as seen from the first. */
            template<typename Axis = length_input>
            std::pair<particle_id, particle_id> add_binary(
                const body_properties& first, const body_properties& second,
                const math::orbit::orbital_elements<real, Axis>& orbit);

            /** Insert in input order. A failure preserves all existing bodies and IDs. */
            std::vector<particle_id> add(std::span<const particle<real>> bodies);
            std::vector<particle_id> add(std::span<const orbital_body<real>> bodies);
            std::vector<particle_id> add(particle_id primary,
                                         std::span<const orbital_body<real>> bodies);
            std::vector<particle_id> add(
                particle_id primary, std::span<const body_properties> bodies,
                std::span<const math::orbit::orbital_elements<real, length_input>> orbits);

            /**
             * Copy the subsystem into this batch with its barycenter on the supplied orbit.
             * The hierarchy exists only during initialization. All particles then participate
             * in the same N-body gravity calculation.
             */
            template<typename Axis = length_input>
            std::vector<particle_id> add(const particle_batch& subsystem,
                                         const math::orbit::orbital_elements<real, Axis>& orbit);

            template<typename Axis = length_input>
            std::vector<particle_id> add(particle_id primary, const particle_batch& subsystem,
                                         const math::orbit::orbital_elements<real, Axis>& orbit);

            void shift_to_barycentric_frame();

            /**
             * Return the former slot or nullopt. Later slots shift down in order and IDs stay
             * stable.
             */
            std::optional<std::size_t> erase(particle_id id);

            /** Reserve space for n active particles without changing the size. */
            void reserve(std::size_t n);

            /** Unknown or erased IDs throw std::out_of_range. */
            [[nodiscard]] std::size_t slot_for(particle_id id) const;

            /** Borrow the active IDs in storage order. */
            [[nodiscard]] std::span<const particle_id> ids() const noexcept { return ids_; }

            /** Borrow the names in storage order. */
            [[nodiscard]] std::span<const std::string> names() const noexcept { return names_; }

            /** Borrow the masses in storage order, including zero-mass tracers. */
            [[nodiscard]] std::span<const real> masses() const noexcept { return masses_; }

            /** Borrow the physical radii in storage order. */
            [[nodiscard]] std::span<const real> radii() const noexcept { return radii_; }

            /** Borrow the initial positions and velocities in storage order. */
            [[nodiscard]] const ode::state<real>& initial_state() const noexcept
            {
                return initial_state_;
            }

            /** Return the number of active particles. */
            [[nodiscard]] std::size_t size() const noexcept { return ids_.size(); }

        private:
            std::optional<astro::unit_system> units_;
            std::optional<particle_id> primary_;
            particle<real> resolve(const body_properties& body) const;

            template<typename Axis>
            auto orbital_state(particle_id primary, real mass,
                               const math::orbit::orbital_elements<real, Axis>& orbit) const;

            /* Insertion and rollback keep every particle field at the same length. */
            auto insert_group(auto insert);
            std::vector<particle_id> add_many(std::size_t count, auto insert);
            void insert_at(particle_id id, const particle<real>& body, std::size_t slot);
            void invalidate(particle_id id, std::size_t slot);
            void reserve_ids(std::size_t extra);
            void append(particle_id id, const particle<real>& body);
            void truncate(std::size_t slot);
            void erase_fields(std::size_t slot);

            /** Return the active slot, or std::nullopt for an unknown or erased ID. */
            [[nodiscard]] std::optional<std::size_t> find_slot(particle_id id) const noexcept;

            /* For each active slot i, slots_[ids_[i].value] == i. Erased IDs have no active slot. */
            std::vector<particle_id> ids_; /**< Active IDs indexed by storage slot. */
            std::vector<std::string> names_;
            std::vector<real> masses_;
            std::vector<real> radii_;
            ode::state<real> initial_state_;

            /** Indexed by ID. Its length gives the next ID to issue. */
            std::vector<std::size_t> slots_;

            /** Mark an erased ID without shifting later IDs. */
            static constexpr std::size_t invalid_slot =
                std::numeric_limits<std::size_t>::max();
    };

    /** Return true when the batch has no active particles. */
    template<math::floating_point real>
    [[nodiscard]] bool is_empty(const particle_batch<real>& batch) noexcept;

    /** Copy the initial particle. Unknown or erased IDs throw std::out_of_range. */
    template<math::floating_point real>
    [[nodiscard]] particle<real> get_particle(const particle_batch<real>& batch, particle_id id);
}

#include "particle_batch.tpp"
#include "collection_initialization.tpp"
#include "orbital_initialization.tpp"
#include "subsystem_initialization.tpp"
