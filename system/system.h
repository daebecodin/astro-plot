/** @file */
#pragma once

#include "system_config.h"
#include "barnes_hut.h"
#include "particle/particle_batch.h"
#include "ode/core/ode_state.h"

#include <memory>
#include <utility>

namespace astro::nbody
{
    /**
     * The system retains the original batch. Each solver evolves its own copy of the initial state.
     * Gravity uses the positions supplied for the current stage.
     */
    template<math::floating_point real = double>
    class system
    {
        public:
            /**
             * Require a nonempty batch and valid gravity settings. Zero-mass tracers are allowed.
             */
            explicit system(particle::particle_batch<real>&& particles,
                            system_options<real> options = {});

            explicit system(const particle::particle_batch<real>& particles,
                            system_options<real> options = {})
                : system(particle::particle_batch<real>(particles), options)
            {}

            [[nodiscard]] astro::unit_system units() const noexcept
            {
                return particles_.units().value_or(astro::units::si);
            }

            /** Reject overflow and underflow before narrowing to the solver precision. */
            [[nodiscard]] real time_value(astro::duration input) const
            {
                return numeric::checked_cast<real>(units().convert(input));
            }

            /** Borrow the particle properties and original storage order. */
            [[nodiscard]] const particle::particle_batch<real>& particles() const noexcept
            {
                return particles_;
            }

            /** Borrow the initial positions and velocities for solver initialization. */
            [[nodiscard]] const ode::state<real>& initial_state() const noexcept
            {
                return particles_.initial_state();
            }

            /** Borrow the physical parameters used by every evaluation. */
            [[nodiscard]] const system_config<real>& config() const noexcept { return config_; }

            /**
             * Write dr/dt = v and dv/dt = a at the supplied stage. Input and output sizes must
             * match the batch.
             * Discard output on failure, including coincident particles with zero softening.
             */
            void operator()(real t, const ode::state<real>& state,
                            ode::derivative<real>& out) const
            {
                barnes_hut<real> tree;
                (*this)(t, state, out, tree);
            }

            /** Reuse caller-owned workspace without mutating the shared system. */
            void operator()(real t, const ode::state<real>& state, ode::derivative<real>& out,
                            barnes_hut<real>& tree) const;

        private:
            /* Resolve and validate before moving the caller's particle arrays. */
            system_config<real> config_;
            particle::particle_batch<real> particles_;
    };

    /** Share an immutable system without copying particle storage.
     * Validation failures leave particles intact. Success leaves it moved from.
     */
    template<math::floating_point real>
    [[nodiscard]] std::shared_ptr<const system<real>>
    make_system(particle::particle_batch<real>& particles, system_options<real> options = {});
}

#include "system.tpp"
