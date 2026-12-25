/**
 * @file ode.h
 * @brief Provides the ODE state types, solver bases, workspaces and integration methods.
 */
#pragma once

#include "core/ode_state.h"
#include "core/ode_concepts.h"
#include "core/ode_base.h"
#include "core/ode_fixed.h"
#include "core/ode_adaptive.h"
#include "core/ode_embedded.h"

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
