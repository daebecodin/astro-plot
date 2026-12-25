#pragma once

#include "ode/core/ode_fixed.h"
#include "math/jacobi.h"
#include "math/grav.h"

#include <optional>
#include <span>
#include <vector>

namespace ode
{
    /**
     * @brief Second-order, synchronized WHFast with Jacobi coordinates.
     * @tparam real Floating-point type of the particle state.
     * @details Order bodies from a positive-mass primary outward. The system must
     * supply full position-dependent accelerations in inertial coordinates.
     * Each step evaluates the system once at its midpoint and returns synchronized
     * Cartesian positions and velocities. No symplectic correctors are applied.
     * Use a constant timestep for long-term symplectic integration. Avoid close
     * encounters and zero Jacobi separations, even with softened gravity.
     */
    template<math::Real real = double>
    class OdeWHFast : public OdeFixed<OdeWHFast<real>, real>
    {
        using Base = OdeFixed<OdeWHFast<real>, real>;
        using Constant = math::grav::constant_type<real>;
        friend Base;

        public:
            /// Construct an integrator with a positive, finite timestep.
            explicit OdeWHFast(real dt);

        private:
            void refresh_transform(std::span<const real> masses, Constant G);

            State<real> trial_;       ///< Jacobi state during the split step.
            State<real> midpoint_;    ///< Cartesian input for the system callback.
            Derivative<real> slope_;  ///< Full midpoint derivative.
            std::optional<math::orbit::JacobiTransform<real>> transform_;
            std::vector<real> masses_; ///< Owned cache key, never a borrowed view.
            Constant gravity_{};

            void prepare_workspace(std::span<const real> masses, Constant G);
            void initialize_trial();

            template<typename System>
                requires NBodySystem<System, real>
            void kick(const System& system, real dt);

            template<typename System>
                requires NBodySystem<System, real>
            void step_(const System& system, real dt);
    };
}

#include "ode_whfast.tpp"
