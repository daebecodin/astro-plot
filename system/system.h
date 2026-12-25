/** @file */
#pragma once

#include "system_config.h"
#include "barnes_hut.h"
#include "particle/particle_batch.h"
#include "ode/core/ode_state.h"

#include <memory>

namespace nbody
{
    /**
     * The system retains the original batch. Each solver evolves its own copy of the initial state.
     * Gravity uses the positions supplied for the current stage.
     */
    template<math::Real real = double>
    class System
    {
        public:
            /**
             * Require a nonempty batch and valid gravity settings. Zero-mass tracers are allowed.
             */
            explicit System(particle::ParticleBatch<real> particles,
                            SystemConfig<real> config = {});

            /** Borrow the particle properties and original storage order. */
            [[nodiscard]] const particle::ParticleBatch<real>& particles() const noexcept { return particles_; }

            /** Borrow the initial positions and velocities for solver initialization. */
            [[nodiscard]] const ode::State<real>& initial_state() const noexcept { return particles_.initial_state(); }

            /** Borrow the physical parameters used by every evaluation. */
            [[nodiscard]] const SystemConfig<real>& config() const noexcept { return config_; }

            /**
             * Write dr/dt = v and dv/dt = a at the supplied stage. Input and output sizes must
             * match the batch.
             * Discard output on failure, including coincident particles with zero softening.
             */
            void operator()(real t, const ode::State<real>& state,
                            ode::Derivative<real>& out) const
            {
                BarnesHut<real> tree;
                (*this)(t, state, out, tree);
            }

            /** Reuse caller-owned workspace without mutating the shared system. */
            void operator()(real t, const ode::State<real>& state, ode::Derivative<real>& out,
                            BarnesHut<real>& tree) const;

        private:
            particle::ParticleBatch<real> particles_;
            SystemConfig<real> config_;
    };

    /** Share an immutable system without copying particle storage.
     * Validation failures leave particles intact. Success leaves it moved from.
     */
    template<math::Real real>
    [[nodiscard]] std::shared_ptr<const System<real>>
    make_system(particle::ParticleBatch<real>& particles, SystemConfig<real> config = {});
}

#include "system.tpp"
