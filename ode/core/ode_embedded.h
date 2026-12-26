#pragma once

#include "ode_adaptive.h"

namespace astro::ode
{
    /** Embedded Runge–Kutta pairs estimate error by comparing two solution orders. */
    template<typename Integrator, math::floating_point real = double>
    class ode_embedded : public ode_adaptive<Integrator, real>
    {
        protected:
            using base_type = ode_adaptive<Integrator, real>;
            using base_type::base_type;
            using typename base_type::step_result;

            /* The higher-order candidate stays in the concrete solver's trial buffer. */
            state<real> low_;

            /** Compare both estimates and propose a step for a lower-order method of order p. */
            [[nodiscard]] step_result estimate(const state<real>& high, real dt, unsigned p) const;

        private:
            friend base_type;

            step_result step_(ode_function<real> auto& function, real dt);
            void commit_() noexcept;

            [[nodiscard]] real field_error(const vec3_soa<real>& initial,
                                           const vec3_soa<real>& high,
                                           const vec3_soa<real>& low) const;
    };
}

#include "ode_embedded.tpp"
