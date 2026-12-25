#pragma once

#include "ode_adaptive.h"

namespace ode
{
    /** Embedded Runge–Kutta pairs estimate error by comparing two solution orders. */
    template<typename Integrator, math::Real real = double>
    class OdeEmbedded : public OdeAdaptive<Integrator, real>
    {
        protected:
            using Base = OdeAdaptive<Integrator, real>;
            using Base::Base;
            using typename Base::StepResult;

            /* The higher-order candidate stays in the concrete solver's trial buffer. */
            State<real> low_;

            /** Compare both estimates and propose a step for a lower-order method of order p. */
            [[nodiscard]] StepResult estimate(const State<real>& high, real dt, unsigned p) const;

        private:
            friend Base;

            StepResult step_(OdeFunction<real> auto& function, real dt);
            void commit_() noexcept;

            [[nodiscard]] real field_error(const Vec3SoA<real>& initial, const Vec3SoA<real>& high,
                                           const Vec3SoA<real>& low) const;
    };
}

#include "ode_embedded.tpp"
