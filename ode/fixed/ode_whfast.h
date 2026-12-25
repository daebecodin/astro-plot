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
     * Second-order WHFast in Jacobi coordinates. Order bodies from a positive-mass primary outward.
     * Supply full position-dependent inertial accelerations at the midpoint. Each step returns
     * synchronized Cartesian positions and velocities without symplectic correctors.
     * Keep dt constant for long runs. Avoid close encounters and zero Jacobi separations, even with
     * softening.
     */
    template<math::Real real = double>
    class OdeWHFast : public OdeFixed<OdeWHFast<real>, real>
    {
        using Base = OdeFixed<OdeWHFast<real>, real>;
        using Constant = math::grav::constant_type<real>;
        friend Base;

        public:
            /** Construct an integrator with a positive, finite timestep. */
            explicit OdeWHFast(real dt);

        private:
            void refresh_transform(std::span<const real> masses, Constant G);

            State<real> trial_;       /**< Jacobi state during the split step. */
            State<real> midpoint_;    /**< Cartesian input for the system callback. */
            Derivative<real> slope_;  /**< Full midpoint derivative. */
            std::optional<math::orbit::JacobiTransform<real>> transform_;
            std::vector<real> masses_; /**< Owned cache key, never a borrowed view. */
            Constant gravity_{};

            void prepare_workspace(std::span<const real> masses, Constant G);
            void initialize_trial();

            void kick(const NBodySystem<real> auto& system, real dt);

            void step_(const NBodySystem<real> auto& system, real dt);
    };
}

#include "ode_whfast.tpp"
