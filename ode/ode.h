/** @file */
/* Public ODE types and integration methods. */
#pragma once

#include "core/ode_state.h"
#include "core/ode_concepts.h"
#include "core/ode_base.h"
#include "core/ode_fixed.h"
#include "core/ode_adaptive.h"
#include "core/ode_embedded.h"

#include "util/ode_tableau.h"
#include "util/ode_rk.h"
#include "util/ode_erk.h"

#include "fixed/ode_euler.h"
#include "fixed/ode_euler_cromer.h"
#include "fixed/ode_leapfrog.h"
#include "fixed/ode_rk_4.h"
#include "fixed/ode_adams_bashforth.h"
#include "fixed/ode_whfast.h"

#include "adaptive/ode_rkf_45.h"
#include "adaptive/ode_dopri_54.h"
#include "adaptive/ode_rkf_78.h"
#include "adaptive/ode_vern_65.h"
#include "adaptive/ode_gr_15.h"

namespace ode
{
    /** Group fixed methods by precision without adding storage or runtime dispatch. */
    template<math::Real real = double>
    struct Fixed
    {
        using Euler = OdeEuler<real>;
        using EulerCromer = OdeEulerCromer<real>;
        using Leapfrog = OdeLeapfrog<real>;
        using RK4 = OdeRK4<real>;
        using AdamsBashforth = OdeAdamsBashforth<real>;
        using WHFast = OdeWHFast<real>;
    };

    /** These aliases construct the same independent solvers as the individual classes. */
    template<math::Real real = double>
    struct Embedded
    {
        using RKF45 = OdeRKF45<real>;
        using DoPri54 = OdeDoPri54<real>;
        using RKF78 = OdeRKF78<real>;
        using Vern65 = OdeVern65<real>;
    };

    /** All adaptive methods, including the second-order Gauss–Radau solver. */
    template<math::Real real = double>
    struct Adaptive : Embedded<real>
    {
        using GR15 = OdeGR15<real>;
    };
}
