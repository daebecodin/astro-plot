/** @file test_integrator.h
 *  @brief Exercise fixed-step dispatch without integrating a physical model.
 */
#pragma once

#include "ode/core/ode_fixed.h"

namespace ode::testing
{
    /** @brief Evaluate at the start and midpoint of each step, leaving the state unchanged. */
    template<math::Real real = double>
    class TestIntegrator : public OdeFixed<TestIntegrator<real>, real>
    {
        using Base = OdeFixed<TestIntegrator<real>, real>;
        friend Base;

        public:
            explicit TestIntegrator(real dt) : Base("Test", "TestIntegrator", dt) {}

        private:
            Derivative<real> derivative_;

            template<typename Function>
                requires OdeFunction<Function, real>
            void step_(Function& function, real dt)
            {
                derivative_.resize(this->get_size());
                this->evaluate(function, this->t_, this->sol_, derivative_);
                this->evaluate(function, this->t_ + dt / real{2}, this->sol_, derivative_);
            }
    };
}
