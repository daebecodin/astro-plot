/* Exercise fixed-step dispatch without integrating a physical model. */
#pragma once

#include "ode/core/ode_fixed.h"

namespace astro::ode::testing
{
    /* Evaluate at the start and midpoint of each step, leaving the state unchanged. */
    template<math::floating_point real = double>
    class TestIntegrator : public ode_fixed<TestIntegrator<real>, real>
    {
        using Base = ode_fixed<TestIntegrator<real>, real>;
        friend Base;

        public:
            explicit TestIntegrator(real dt) : Base("Test", "TestIntegrator", dt) {}

        private:
            derivative<real> derivative_;

            template<typename Function>
                requires ode_function<Function, real>
            void step_(Function& function, real dt)
            {
                derivative_.resize(this->get_size());
                this->evaluate(function, this->t_, this->sol_, derivative_);
                this->evaluate(function, this->t_ + dt / real{2}, this->sol_, derivative_);
            }
    };
}
