/** @file system.h
 * @brief Shared initial conditions and Newtonian equations of motion.
 */
#pragma once

#include "system_config.h"
#include "particle/particle_batch.h"
#include "ode/core/ode_state.h"

namespace nbody
{
    /**
     * @brief A physical system that can be passed directly to an ODE solver.
     * @tparam real Floating-point type of the particle data and state.
     *
     * Each solver evolves its own copy of initial_state(). The system retains
     * the original batch and evaluates gravity at the supplied stage positions.
     */
    template<math::Real real = double>
    class System
    {
        public:
            /**
             * @brief Construct a system from a nonempty batch, including tracers.
             * @param particles Batch to copy or move into the system.
             * @param config Gravitational constant and softening in consistent units.
             * @throws std::invalid_argument For an empty batch or invalid configuration.
             */
            explicit System(particle::ParticleBatch<real> particles,
                            SystemConfig<real> config = {});

            /// Borrow the particle properties and original storage order.
            [[nodiscard]] const particle::ParticleBatch<real>& particles() const noexcept;

            /// Borrow the initial positions and velocities for solver initialization.
            [[nodiscard]] const ode::State<real>& initial_state() const noexcept;

            /// Borrow the physical parameters used by every evaluation.
            [[nodiscard]] const SystemConfig<real>& config() const noexcept;

            /**
             * @brief Evaluate \f$\dot{\mathbf r}=\mathbf v\f$ and
             * \f$\dot{\mathbf v}=\mathbf a(\mathbf r)\f$ using direct summation.
             * @param t Stage time. Newtonian gravity has no explicit time dependence.
             * @param state Current stage in the original particle order.
             * @param out Preallocated derivatives for all particles.
             * @throws std::invalid_argument For inconsistent sizes or invalid gravity inputs.
             * @throws std::domain_error For coincident particles with zero softening.
             * @note Discard the output if evaluation throws.
             */
            void operator()(real t, const ode::State<real>& state,
                            ode::Derivative<real>& out) const;

        private:
            particle::ParticleBatch<real> particles_;
            SystemConfig<real> config_;
    };
}

#include "system.tpp"
