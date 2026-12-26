#pragma once

#include "ode/core/ode_fixed.h"
#include "math/jacobi.h"
#include "math/grav.h"

#include <optional>
#include <span>
#include <vector>

namespace astro::ode
{
    /**
     * Second-order WHFast in Jacobi coordinates. Order bodies from a positive-mass primary outward.
     * Supply full position-dependent inertial accelerations at the midpoint. Each step returns
     * synchronized Cartesian positions and velocities without symplectic correctors.
     * Keep dt constant for long runs. Avoid close encounters and zero Jacobi separations, even with
     * softening.
     */
    template<math::floating_point real = double>
    class ode_whfast : public ode_fixed<ode_whfast<real>, real>
    {
        using base_type = ode_fixed<ode_whfast<real>, real>;
        using constant_type = math::grav::constant_type<real>;
        friend base_type;

        public:
            /** Construct an integrator with a positive, finite timestep. */
            explicit ode_whfast(real dt);

        private:
            void refresh_transform(std::span<const real> masses, constant_type G);

            state<real> trial_;       /**< Jacobi state during the split step. */
            state<real> midpoint_;    /**< Cartesian input for the system callback. */
            derivative<real> slope_;  /**< Full midpoint derivative. */
            std::optional<math::orbit::jacobi_transform<real>> transform_;
            std::vector<real> masses_; /**< Owned cache key, never a borrowed view. */
            constant_type gravity_{};

            void prepare_workspace(std::span<const real> masses, constant_type G);
            void initialize_trial();

            void kick(const nbody_system<real> auto& system, real dt);

            void step_(const nbody_system<real> auto& system, real dt);
    };
}

#include "ode_whfast.tpp"
