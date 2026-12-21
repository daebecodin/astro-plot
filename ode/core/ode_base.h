#pragma once

namespace ode
{
    /** @brief Common base for ODE solvers. The template parameter identifies the concrete solver for static dispatch. */
    template<typename Derived>
    class OdeBase
    {
    };
}
